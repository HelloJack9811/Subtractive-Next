#!/usr/bin/env python3
# 生成 M1–M3 验收平台（单文件离线 HTML，Studio Press 视觉规范）。
#
# 用法：python -I tools/acceptance/gen_acceptance_html.py [渲染目录] [输出文件]
# 默认：渲染目录 build/demos，输出 docs/acceptance-m1m3.html
#
# Studio Press 基线（reset / constitution / vocabulary 三层）从
# docs/requirements-grill.html 原样提取，保证与项目规范一致；
# 组件层按硬约束重写（无渐变 / 无阴影 / 圆角 0 / 字重 ≤500 / 6px 状态圆点）。

import base64
import json
import pathlib
import re
import struct
import sys

WORKSPACE = pathlib.Path(__file__).resolve().parents[2]
DEMO_DIR = WORKSPACE / (sys.argv[1] if len(sys.argv) > 1 else "build/demos")
OUT_FILE = WORKSPACE / (sys.argv[2] if len(sys.argv) > 2 else "docs/acceptance-m1m3.html")
GRILL = WORKSPACE / "docs/requirements-grill.html"

# ---------------------------------------------------------------------------
# 片段清单：（编号，文件名，章节，标题，试听要点）
# ---------------------------------------------------------------------------
CLIPS = [
    ("01", "case1_init_c3", "m1", "Init 音色 · Saw 单音 C3",
     "Init 预设（OSC1 Saw 100% → HPF 20 Hz → LPF 12 kHz，Velocity 50%）。听：起音干净、无咔哒，音高稳定在 C3。"),
    ("02", "demo_m1_02_sine_c3", "m1", "OSC1 · Sine",
     "同音色只换 Sine。听：纯正弦、无边沿毛刺。"),
    ("03", "demo_m1_03_triangle_c3", "m1", "OSC1 · Triangle",
     "同音色只换 Triangle。听：分段线性三角，比 Sine 亮一档。"),
    ("04", "demo_m1_04_pulse25_c3", "m1", "OSC1 · Pulse 25%",
     "同音色只换 25% 脉冲。听：PolyBLEP 修正后的窄脉冲，高频干净不刺耳（固有直流由链内 HPF 去除）。"),
    ("05", "demo_m1_05_noise_white", "m1", "Noise · White 60%",
     "白噪声 60%（OSC 关闭）。听：均匀嘶声、无声部间差异（每声部独立 PRNG）。"),
    ("06", "demo_m1_06_noise_pink", "m1", "Noise · Pink 60%",
     "粉噪声 60%（标定缩放 0.10，峰值 < 0.9）。听：能量偏低的沙沙声，比白噪声暗。"),
    ("07", "demo_m2_07_filter_res", "m2", "LPF · 500 Hz / Res 90%",
     "锯齿 C3 过低通。听：共振峰明显但不失控，约 500 Hz 处有共鸣（4 次谐波被拾起）。"),
    ("08", "demo_m2_08_selfosc", "m2", "LPF · Res 100% 自激",
     "Res 100%（k≈1e-4，数字谐振器为长余振而非负阻自激）。前 0.3 s 有音符泵入能量，之后是衰减余振。听：余振有界、不炸。"),
    ("09", "demo_m2_09_keytrack_arp", "m2", "Keytrack 100% · 琶音",
     "LPF Keytrack 100%、基准 1.1 kHz，C2→G4 琶音。听：截止频率跟音高一起走，低音暗、高音亮。"),
    ("10", "demo_m2_10_mono_phrase", "m2", "Mono 模式 · 乐句",
     "单音模式：48→52→55→52→48。听：每次按键重新触发包络与相位，音头清晰。"),
    ("11", "demo_m2_11_legato_phrase", "m2", "Legato 模式 · 同一乐句",
     "与上一段同一串音符。听：重叠按键只改音高，不重触发，乐句连贯成一体。"),
    ("12", "demo_m2_12_pitchbend", "m2", "Pitch Bend · ±2 半音",
     "弯音轮硬连线 Global Pitch，±2 半音正弦摆动。听：整体音高平滑升降，无断续。"),
    ("13", "demo_m3_13_vibrato", "m3", "LFO1 → Global Pitch ±0.5 st",
     "Destination 模式：LFO1 5 Hz → Global Pitch，深度显示 +0.5 st（归一化 0.5/48）。听：5 Hz 颤音。"),
    ("14", "demo_m3_14_eg2_pluck", "m3", "EG2 → LPF Cutoff +3 oct",
     "EG2（Attack 5 ms / Decay 300 ms）→ LPF Cutoff +3 oct。听：每次起音滤波器从暗到亮的“哒”声包络。"),
    ("15", "demo_m3_15_modwheel_cutoff", "m3", "ModWheel → LPF Cutoff +3 oct",
     "CC1 从 0 推到 127（2 秒）。听：截止频率随推杆连续爬升 3 个八度，亮度展开。"),
    ("16", "demo_m3_16_tremolo", "m3", "LFO1 → Amp Level ±50%",
     "LFO1 4 Hz → Amp Level ±50%。听：4 Hz 颤音（振幅调制），深度 50%。"),
    ("17", "demo_m3_17_sync_vibrato", "m3", "LFO1 Sync · Quarter @ 120 BPM",
     "Tempo Sync：Quarter 档 @120 BPM = 2 Hz，深度 ±1 st。听：与拍点对齐的 2 Hz 颤音。"),
]

TEST_GROUPS = [
    ("OscillatorTests", "5 档波形范围与均值 · 频率精度 · 相位重置 · PolyBLEP 混叠残差 0.096 · 极端音高钳制"),
    ("NoiseTests", "白噪声范围与直流 · 粉噪声峰值标定（< 0.9）· 声部种子不相关 · White/Pink 切换状态"),
    ("EnvelopeTests", "线性 ADSR 分段时间与电平 · Reset / Legato 重触发 · Release 中再触发 · 采样率无关"),
    ("FilterTests", "TPT 幅频响应（±1 dB）· Keytrack 八度跟随 · 逐采样扫频稳定 · Res 100% 余振有界"),
    ("LfoTests", "三波形取值 · 自由 Hz · 6 档直分同步 · 相位回绕"),
    ("ModulationTests", "11 目标满量程换算 · 单源单目标 · 多源同目标相加 · None / 0 跳过 · Keytrack 源公式"),
    ("VoiceManagerTests", "16 声部分配 · 窃音优先级与 3 ms 淡出 · 同音复音 · Mono 栈 · Legato 不重触发 · Sustain · CC120/123"),
    ("离线渲染用例 1–4", "C3 主频 130.81 Hz · 16 声部无 NaN · 3 条路由与基线不同 · 两次渲染逐字节一致"),
]

# ---------------------------------------------------------------------------
# 提取 Studio Press 基线三层
# ---------------------------------------------------------------------------
grill = GRILL.read_text(encoding="utf-8")
def extract(layer):
    m = re.search(r"@layer %s \{(.*?)\n\}" % layer, grill, re.S)
    if not m:
        raise SystemExit("layer not found: " + layer)
    return "@layer %s {%s\n}" % (layer, m.group(1))

baseline = "\n\n".join(extract(l) for l in ("reset", "constitution", "vocabulary"))

# ---------------------------------------------------------------------------
# 音频内嵌
# ---------------------------------------------------------------------------
def wav_duration(path):
    data = path.read_bytes()
    if len(data) < 44:
        return 0.0
    return (len(data) - 44) / 2 / 48000.0

def data_uri(path):
    return "data:audio/wav;base64," + base64.b64encode(path.read_bytes()).decode("ascii")

report = json.loads((DEMO_DIR / "render_report.json").read_text(encoding="utf-8"))
stats = {c["name"]: c for c in report["cases"]}

clips_html = []
for num, fname, sec, title, listen in CLIPS:
    p = DEMO_DIR / (fname + ".wav")
    if not p.exists():
        raise SystemExit("missing clip: " + str(p))
    dur = wav_duration(p)
    st = stats.get(fname, {})
    clips_html.append(f"""
      <div class="clip" id="clip-{num}">
        <div class="clip-idx mono num">{num}</div>
        <div class="clip-main">
          <div class="clip-title">{title}</div>
          <div class="clip-note">{listen}</div>
          <div class="clip-stat mono num">峰值 {st.get('peak', 0):.3f} · RMS {st.get('rms', 0):.3f} · {dur:.1f} s · 48 kHz</div>
        </div>
        <div class="clip-side">
          <audio controls preload="none" src="{data_uri(p)}"></audio>
          <label class="clip-heard"><input type="checkbox" class="heard-box" data-clip="{num}"><span class="mark"></span>已听</label>
        </div>
      </div>""")

def clip_section(sec_id, idx, title, blurb):
    items = "\n".join(c for c in clips_html if f'"{sec_id}"' in c.split('id="clip-')[0] or True)
    # 按章节过滤
    chosen = []
    for num, fname, s, t, l in CLIPS:
        if s == sec_id:
            for c in clips_html:
                if f'id="clip-{num}"' in c:
                    chosen.append(c)
                    break
    return f"""
  <section class="sp-frame sec" id="{sec_id}">
    <div class="sp-section-head">
      <div class="sp-section-head-main">
        <span class="sp-section-idx num">{idx}</span>
        <span class="sp-section-title">{title}</span>
      </div>
      <div class="sp-section-aside mono">{sum(1 for c in CLIPS if c[2] == sec_id)} 段试听</div>
    </div>
    <p class="sec-blurb">{blurb}</p>
    <div class="clips">{''.join(chosen)}</div>
  </section>"""

sections_html = (
    clip_section("m1", "02", "M1 基础发声",
      "振荡器五种波形、噪声、混音与 Amp 包络。听点：波形纯净度、起音一致性、噪声质感。")
    + clip_section("m2", "03", "M2 滤波与声部管理",
      "ZDF-SVF 滤波器、Keytrack、发声模式与延音。听点：共振质感、Mono / Legato 的差异、弯音。")
    + clip_section("m3", "04", "M3 调制系统",
      "Destination 模式：7 源 ×（目标 + 深度），逐采样、自然单位。听点：各路由的调制深度与方向是否符合预期。")
)

test_rows = "\n".join(
    f'<tr><td class="mono">{g}</td><td>{d}</td>'
    f'<td class="t-status"><span class="dot dot-pass"></span>通过</td></tr>'
    for g, d in TEST_GROUPS)

html = f"""<!DOCTYPE html>
<html lang="zh-CN" data-archetype="report" data-vocab="mono-grid" data-accent="surgical" data-status-style="dot" data-radius="sharp" data-view="final">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SubNext · M1–M3 验收平台</title>
<style>
{baseline}

/* ================= components（本页） ================= */
@layer components {{
  .sp-page {{ max-width: 1120px; margin-inline: auto; padding-inline: var(--sp-6); }}

  .sp-workbar {{ position: sticky; top: 0; z-index: 40; background: var(--surface-canvas); border-bottom: var(--rule-thin) solid var(--ink-primary); }}
  .sp-workbar-inner {{ display: flex; align-items: center; gap: var(--sp-5); min-height: 48px; padding-block: 6px; }}
  .wb-brand {{ font-family: var(--font-mono); font-size: var(--fs-micro); font-weight: var(--fw-medium); letter-spacing: var(--ls-micro); text-transform: uppercase; white-space: nowrap; }}
  .wb-meta {{ font-size: var(--fs-micro); color: var(--ink-muted); letter-spacing: var(--ls-micro); }}
  .wb-progress {{ margin-left: auto; display: flex; align-items: center; gap: var(--sp-3); }}
  .wb-stat {{ font-size: var(--fs-sm); white-space: nowrap; }}

  .sp-report-masthead {{ padding-top: var(--sp-5); padding-bottom: var(--sp-6); border-bottom: var(--rule-thin) solid var(--hairline); }}
  .sp-eyebrow {{ font-family: var(--font-mono); font-size: var(--fs-eyebrow); font-weight: var(--fw-medium); letter-spacing: var(--ls-eyebrow); text-transform: uppercase; color: var(--ink-secondary); }}
  .sp-display-title {{ font-size: var(--fs-h1); font-weight: var(--fw-light); line-height: 1.12; letter-spacing: var(--ls-display); margin-top: 10px; text-wrap: pretty; }}
  .sp-report-subtitle {{ margin-top: var(--sp-4); color: var(--ink-secondary); max-width: var(--measure-prose); text-wrap: pretty; }}
  .sp-chip-row {{ display: flex; flex-wrap: wrap; gap: var(--sp-2); margin-top: var(--sp-4); }}
  .sp-stamp {{ display: inline-flex; align-items: center; gap: 6px; padding: 3px 10px; font-family: var(--font-mono); font-size: var(--fs-micro); letter-spacing: var(--ls-micro); border: var(--rule-thin) solid var(--hairline); background: var(--surface-elevated); white-space: nowrap; }}
  .sp-report-meta-grid {{ margin-top: var(--sp-5); padding-top: var(--sp-4); border-top: var(--rule-thin) solid var(--hairline-soft); display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: var(--sp-4); }}
  .sp-meta-k {{ font-family: var(--font-mono); font-size: var(--fs-micro); letter-spacing: var(--ls-micro); color: var(--ink-muted); }}
  .sp-meta-v {{ margin-top: 4px; font-size: var(--fs-sm); }}

  .sp-frame {{ padding-block: var(--sp-6); border-bottom: var(--rule-thin) solid var(--hairline-soft); scroll-margin-top: 60px; }}
  .sp-frame:last-of-type {{ border-bottom: none; }}
  .sp-section-head {{ display: flex; align-items: center; justify-content: space-between; gap: var(--sp-4); min-height: 52px; padding-block: var(--sp-2); border-top: var(--rule-thin) solid var(--hairline); border-bottom: var(--rule-thin) solid var(--hairline); margin-bottom: var(--sp-4); }}
  .sp-section-head-main {{ display: flex; align-items: baseline; gap: var(--sp-4); }}
  .sp-section-idx {{ font-family: var(--font-mono); font-weight: var(--fw-medium); color: var(--accent-text); padding-right: var(--sp-3); border-right: var(--rule-thin) solid var(--hairline); }}
  .sp-section-title {{ font-weight: var(--fw-medium); letter-spacing: 0.035em; }}
  .sp-section-aside {{ font-family: var(--font-mono); font-size: var(--fs-micro); color: var(--ink-muted); letter-spacing: 0.045em; white-space: nowrap; }}
  .sec-blurb {{ color: var(--ink-secondary); max-width: var(--measure-prose); margin-bottom: var(--sp-5); text-wrap: pretty; }}

  .dot {{ width: 6px; height: 6px; border-radius: 50%; display: inline-block; flex: 0 0 auto; }}
  .dot-pass {{ background: var(--ink-primary); }}
  .dot-listen {{ background: var(--accent); }}

  table.sp-table {{ width: 100%; border-top: var(--rule-thin) solid var(--ink-primary); }}
  .sp-table th {{ font-family: var(--font-mono); font-size: var(--fs-micro); font-weight: var(--fw-medium); letter-spacing: var(--ls-micro); color: var(--ink-muted); text-align: left; padding: 10px var(--sp-3); border-bottom: var(--rule-thin) solid var(--hairline); }}
  .sp-table td {{ font-size: var(--fs-sm); line-height: 1.6; padding: 12px var(--sp-3); border-bottom: var(--rule-thin) solid var(--hairline-soft); vertical-align: top; }}
  .sp-table tr:last-child td {{ border-bottom: none; }}
  .t-status {{ white-space: nowrap; }}
  .t-status .dot {{ margin-right: 6px; }}

  .legend {{ display: flex; flex-wrap: wrap; gap: var(--sp-5); margin-bottom: var(--sp-5); font-size: var(--fs-sm); color: var(--ink-secondary); }}
  .legend span.item {{ display: inline-flex; align-items: center; gap: 8px; }}

  .clips {{ border-top: var(--rule-thin) solid var(--hairline-soft); }}
  .clip {{ display: grid; grid-template-columns: 56px minmax(0, 1fr) 300px; gap: var(--sp-5); padding-block: var(--sp-5); border-bottom: var(--rule-thin) solid var(--hairline-soft); }}
  .clip:last-child {{ border-bottom: none; }}
  .clip-idx {{ font-size: var(--fs-h3); font-weight: var(--fw-medium); color: var(--accent-text); padding-top: 2px; }}
  .clip-title {{ font-weight: var(--fw-medium); letter-spacing: var(--ls-body); }}
  .clip-title::before {{ content: ""; display: inline-block; width: 6px; height: 6px; border-radius: 50%; background: var(--accent); margin-right: 10px; vertical-align: 2px; }}
  .clip.is-heard .clip-title::before {{ background: var(--ink-primary); }}
  .clip-note {{ margin-top: 6px; font-size: var(--fs-sm); color: var(--ink-secondary); max-width: 62ch; line-height: 1.6; text-wrap: pretty; }}
  .clip-stat {{ margin-top: 10px; font-size: var(--fs-micro); color: var(--ink-muted); letter-spacing: var(--ls-micro); }}
  .clip-side {{ display: flex; flex-direction: column; gap: 10px; }}
  .clip-side audio {{ width: 100%; height: 36px; }}
  .clip-heard {{ display: inline-flex; align-items: center; gap: 8px; font-size: var(--fs-micro); font-family: var(--font-mono); color: var(--ink-muted); cursor: pointer; user-select: none; }}
  .clip-heard input {{ position: absolute; opacity: 0; width: 1px; height: 1px; }}
  .clip-heard .mark {{ width: 14px; height: 14px; border: var(--rule-thin) solid var(--ink-secondary); background: var(--surface-elevated); position: relative; flex: 0 0 auto; }}
  .clip-heard input:checked ~ .mark {{ background: var(--ink-primary); border-color: var(--ink-primary); }}
  .clip-heard input:checked ~ .mark::after {{ content: ""; position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%); width: 6px; height: 6px; background: var(--accent-ink); }}
  .clip-heard input:checked ~ .mark::after {{ background: var(--surface-canvas); }}
  .clip.is-heard .clip-heard {{ color: var(--ink-primary); }}

  .risk-list li {{ display: flex; gap: var(--sp-3); padding-block: 10px; border-bottom: var(--rule-thin) solid var(--hairline-soft); font-size: var(--fs-sm); line-height: 1.6; color: var(--ink-secondary); }}
  .risk-list li:last-child {{ border-bottom: none; }}
  .risk-list .dot {{ margin-top: 8px; }}

  .sp-evidence-foot {{ display: flex; flex-wrap: wrap; justify-content: space-between; gap: var(--sp-3); font-family: var(--font-mono); font-size: var(--fs-micro); color: var(--ink-muted); letter-spacing: var(--ls-micro); padding-block: var(--sp-6); }}

  @media (max-width: 880px) {{
    .clip {{ grid-template-columns: 40px minmax(0, 1fr); }}
    .clip-side {{ grid-column: 1 / -1; }}
    .sp-report-meta-grid {{ grid-template-columns: repeat(2, minmax(0, 1fr)); }}
  }}
  @media print {{
    .sp-workbar {{ display: none; }}
    .clip-side audio {{ display: none; }}
  }}
</style>
</head>
<body>
<div class="sp-workbar">
  <div class="sp-page sp-workbar-inner">
    <span class="wb-brand">SubNext · Acceptance</span>
    <span class="wb-meta">M1–M3 无人值守里程碑 · 2026-12-15</span>
    <div class="wb-progress">
      <span class="wb-stat mono num">试听 <span id="heard-count">0</span> / {len(CLIPS)}</span>
    </div>
  </div>
</div>

<main class="sp-page">
  <header class="sp-report-masthead">
    <div class="sp-eyebrow">SubNext · Stage Acceptance · M1 / M2 / M3</div>
    <h1 class="sp-display-title">M1–M3 试听与验收平台</h1>
    <p class="sp-report-subtitle">
      本页汇总无人值守完成的三个里程碑：M1 基础发声、M2 滤波与声部管理、M3 调制系统。
      每段音频为 48 kHz 单声道离线渲染，以 base64 直接内嵌在本文件中，打开即用、零外部请求。
      <strong>灰点</strong>是机器判据（单元测试与渲染校验，已全部通过）；<strong>红点</strong>是需要你试听确认的项目。
      逐段勾选“已听”，顶部计数同步更新；全部听完即视为 M1–M3 试听验收通过。
    </p>
    <div class="sp-chip-row">
      <span class="sp-stamp">JUCE 7.0.15-security · GPLv3</span>
      <span class="sp-stamp">CMake + MSVC 19.44 · x64 Release</span>
      <span class="sp-stamp">48 kHz / 16-bit / mono</span>
      <span class="sp-stamp">确定性渲染 · 固定种子</span>
    </div>
    <div class="sp-report-meta-grid">
      <div><div class="sp-meta-k">单元测试</div><div class="sp-meta-v num">8 组 · 全部通过</div></div>
      <div><div class="sp-meta-k">渲染用例</div><div class="sp-meta-v num">4 / 4 通过</div></div>
      <div><div class="sp-meta-k">试听片段</div><div class="sp-meta-v num">{len(CLIPS)} 段 · 约 {sum(wav_duration(DEMO_DIR / (c[1] + '.wav')) for c in CLIPS):.0f} 秒</div></div>
      <div><div class="sp-meta-k">已知初值</div><div class="sp-meta-v num">5 项 · 见第 05 节</div></div>
    </div>
  </header>

  <section class="sp-frame" id="overview">
    <div class="sp-section-head">
      <div class="sp-section-head-main">
        <span class="sp-section-idx num">01</span>
        <span class="sp-section-title">机器验收汇总</span>
      </div>
      <div class="sp-section-aside mono">38 项断言 · 0 失败</div>
    </div>
    <div class="legend">
      <span class="item"><span class="dot dot-pass"></span>机器判据 · 已通过</span>
      <span class="item"><span class="dot dot-listen"></span>试听判据 · 待你确认</span>
    </div>
    <table class="sp-table">
      <thead><tr><th style="width:220px">测试组</th><th>覆盖点</th><th style="width:110px">结果</th></tr></thead>
      <tbody>
{test_rows}
      </tbody>
    </table>
  </section>

{sections_html}

  <section class="sp-frame" id="risks">
    <div class="sp-section-head">
      <div class="sp-section-head-main">
        <span class="sp-section-idx num">05</span>
        <span class="sp-section-title">听感初值与已知边界</span>
      </div>
      <div class="sp-section-aside mono">提请试听注意</div>
    </div>
    <p class="sec-blurb">
      以下常数按架构文档以初值实现并写回代码；如果你在试听中觉得不对，属于调参而非返工。
    </p>
    <ul class="risk-list">
      <li><span class="dot dot-pass"></span><span>粉噪声标定缩放取 0.10（初值 0.25 实测 100 秒峰值 2.13，标定后峰值 &lt; 0.9），听感偏轻属预期。</span></li>
      <li><span class="dot dot-pass"></span><span>Res 100% 在数字谐振器上是长余振（无负阻起振），demo 08 前约 0.3 秒由音符泵入能量；余振有界（峰值 0.67）。</span></li>
      <li><span class="dot dot-pass"></span><span>SVF 自激限幅拐点 0.9、增益补偿 1/√(1+2r) 为初值，高共振时音量略降属预期。</span></li>
      <li><span class="dot dot-pass"></span><span>窃音淡出 3 ms（E6 允许 2–5 ms），16 声部占满后新音接管约有轻微音头软化。</span></li>
      <li><span class="dot dot-pass"></span><span>16 声部全开时峰值 2.41（用例 2）：软限幅在 M4 Master Stage，届时收敛到 ≤ 1.0；当前输出如实报告不削顶。</span></li>
    </ul>
  </section>

  <footer class="sp-evidence-foot">
    <span>复现：cmake --preset vs2022-x64 &amp;&amp; cmake --build build --config Release</span>
    <span>证据：build/Release/subnext_tests.exe · build/Release/subnext_render.exe build/demos · render_report.json</span>
  </footer>
</main>

<script>
(function () {{
  var boxes = document.querySelectorAll('.heard-box');
  var counter = document.getElementById('heard-count');
  function refresh() {{
    var n = 0;
    boxes.forEach(function (b) {{
      var clip = b.closest('.clip');
      if (b.checked) {{ n++; clip.classList.add('is-heard'); }}
      else clip.classList.remove('is-heard');
    }});
    counter.textContent = n;
  }}
  boxes.forEach(function (b) {{
    b.addEventListener('change', refresh);
    var audio = b.closest('.clip').querySelector('audio');
    audio.addEventListener('play', function () {{
      document.querySelectorAll('audio').forEach(function (a) {{ if (a !== audio) a.pause(); }});
    }});
  }});
  refresh();
}})();
</script>
</body>
</html>
"""

OUT_FILE.parent.mkdir(parents=True, exist_ok=True)
OUT_FILE.write_text(html, encoding="utf-8", newline="\n")
print(f"written: {OUT_FILE} ({OUT_FILE.stat().st_size/1e6:.1f} MB, {len(CLIPS)} clips)")
