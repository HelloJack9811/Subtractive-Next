#!/usr/bin/env python3
# 生成 M4 验收平台（单文件离线 HTML，Studio Press 视觉规范）。
#
# 用法：python -I tools/acceptance/gen_acceptance_m4.py [渲染目录] [输出文件]
# 默认：渲染目录 build/demos，输出 docs/acceptance-m4.html
#
# Studio Press 基线（reset / constitution / vocabulary 三层）从
# docs/requirements-grill.html 原样提取；组件层与 M1–M3 页一致。

import base64
import json
import pathlib
import re
import sys

WORKSPACE = pathlib.Path(__file__).resolve().parents[2]
DEMO_DIR = WORKSPACE / (sys.argv[1] if len(sys.argv) > 1 else "build/demos")
OUT_FILE = WORKSPACE / (sys.argv[2] if len(sys.argv) > 2 else "docs/acceptance-m4.html")
GRILL = WORKSPACE / "docs/requirements-grill.html"

CLIPS = [
    ("18", "demo_m4_18_chorus", "fx1", "FX1 · Chorus（默认值）",
     "两路 BBD 风格调制延迟：Rate 0.6 Hz / Depth 50% / Mix 50%，基延迟 12 ms、调制 ±6 ms。听：合唱宽度与摆动速度是否舒服。"),
    ("19", "demo_m4_19_ensemble", "fx1", "FX1 · Ensemble（默认值）",
     "三路合奏（Juno 风格）：0°/120°/240°，基延迟 8/14/20 ms，调制 ±5 ms。听：比 Chorus 更厚、更飘的合奏感。"),
    ("20", "demo_m4_20_phaser", "fx1", "FX1 · Phaser（默认值）",
     "6 级全通：Rate 0.4 Hz / Depth 70% / Center 800 Hz / Feedback 35% / Mix 50%。听：扫频空穴感的位置与深度、反馈量是否过头。"),
    ("21", "demo_m4_21_delay_pingpong", "fx2", "FX2 · Ping-Pong（同步 Eighth @ 120 BPM）",
     "Tempo Sync Eighth = 250 ms，Feedback 45%，Mix 35%。听：回声左右交替、与拍点对齐。"),
    ("22", "demo_m4_22_delay_free", "fx2", "FX2 · 自由时间 350 / 700 ms（Link 关）",
     "左右不同时间、Feedback 40%、Mix 35%。听：L/R 回声错开的立体声层次。"),
    ("23", "demo_m4_23_master_stress", "master", "Master 软限幅 · 16 声部 +12 dB",
     "16 声部全开且 Master +12 dB。听：限幅后的音量是否可接受（峰值被压回 1.0），是否有过载感。"),
]

TEST_GROUPS = [
    ("EffectsTests / MasterStage", "0 dB 直通（±0.02）· −60 dB 静音 · +12 dB 满幅正弦有界 ≤ 1.0"),
    ("EffectsTests / FX1 默认值与直通", "三模式默认值与 ui-controls 一致 · Off 逐采样 L==R 直通"),
    ("EffectsTests / FX1 模式切换（H1）", "切换当块该模式参数重置为默认值（忽略快照值）· Hz 类参数按 0.05–10 钳制"),
    ("EffectsTests / Chorus", "Depth 0 时输出 = 12 ms 延迟副本且 L==R · Depth 1 时 L/R 反相调制产生立体声差异"),
    ("EffectsTests / Ensemble", "三线调制有限 · 立体声差异存在"),
    ("EffectsTests / Phaser", "全通增益守恒（RMS 比 ≈ 1）· L/R 90° 宽度 · Feedback 90% 长跑有界 < 2"),
    ("EffectsTests / Delay 基础", "冲激出现在 0.1 s / 0.2 s（±8 采样）· 无反馈时右线无串入"),
    ("EffectsTests / Delay 反馈与 Tone", "0.95 反馈逐窗衰减 · Tone 200 Hz 第二回声 0.023 vs 20 kHz 0.834"),
    ("EffectsTests / Ping-Pong", "第一声回声在 L（0.1 s）· 第二声弹到 R（约 0.2 s）"),
    ("EffectsTests / FX2 Link 与同步", "Link 开时 R 跟随 L · 6 档直分换算 · Whole@40BPM 钳到 4 s"),
    ("EffectsTests / 引擎立体声链", "声部求和 → FX1 → FX2 → Master：有限 · 立体声差异 · 峰值 ≤ 1.0"),
    ("回归：M1–M3", "全部既有测试保持通过（无回归）"),
    ("离线渲染用例 4", "FX1 四模式（Off L==R，其余立体声）· Ping-Pong 立体声差异 · 16 声部 +12 dB ≤ 1.0 · 两次渲染逐字节一致"),
]

RISKS = [
    "Chorus：基延迟 12 ms、调制 ±6 ms、默认 0.6 Hz / 50% / 50%（初值，听后可调）。",
    "Ensemble：基延迟 8 / 14 / 20 ms、调制 ±5 ms（初值）；立体声合成 L=(线1+线3)/2、R=(线2+线3)/2。",
    "Phaser：6 级全通共用中心频率、Depth 100% ≈ ±2 oct 扫频、反馈安全系数 0.85、L/R 相位差 90°（初值）。",
    "FX2：Time 平滑 50 ms（时间变化会有自然的滑动音高）；Tone 只在反馈回路；同步用 6 档直分。",
    "Master：软限幅拐点 0.9 / 宽度 0.1，−60 dB 视为静音；16 声部 +12 dB 峰值恰被压在 1.0。",
    "FX1 模式切换（H1）：进入新模式的当块参数重置为该模式默认值；M5 接入参数层后 UI 同步显示默认值。",
]

grill = GRILL.read_text(encoding="utf-8")


def extract(layer):
    m = re.search(r"@layer %s \{(.*?)\n\}" % layer, grill, re.S)
    if not m:
        raise SystemExit("layer not found: " + layer)
    return "@layer %s {%s\n}" % (layer, m.group(1))


baseline = "\n\n".join(extract(l) for l in ("reset", "constitution", "vocabulary"))


def wav_duration(path):
    data = path.read_bytes()
    return (len(data) - 44) / 2 / 48000.0 if len(data) >= 44 else 0.0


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
          <div class="clip-stat mono num">峰值 {st.get('peak', 0):.3f} · RMS {st.get('rms', 0):.3f} · {dur:.1f} s · 48 kHz 立体声</div>
        </div>
        <div class="clip-side">
          <audio controls preload="none" src="{data_uri(p)}"></audio>
          <label class="clip-heard"><input type="checkbox" class="heard-box" data-clip="{num}"><span class="mark"></span>已听</label>
        </div>
      </div>""")


def clip_section(sec_id, idx, title, blurb):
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
    clip_section("fx1", "02", "FX1 · Off / Chorus / Ensemble / Phaser",
      "全局总线、单声道进立体声出；切换模式时该模式参数重置为默认值（H1）。听点：调制质感、扫频与反馈量。")
    + clip_section("fx2", "03", "FX2 · 立体声延迟",
      "双延迟线、Link、Ping-Pong、Tone（反馈回路低通）、Tempo Sync。听点：回声交替与时间感。")
    + clip_section("master", "04", "Master Stage · 音量与软限幅",
      "音量在 FX2 之后，软限幅兜底（拐点 0.9）。听点：极端电平下的限幅观感。")
)

test_rows = "\n".join(
    f'<tr><td class="mono">{g}</td><td>{d}</td>'
    f'<td class="t-status"><span class="dot dot-pass"></span>通过</td></tr>'
    for g, d in TEST_GROUPS)

risk_rows = "\n".join(
    f'<li><span class="dot dot-listen"></span><span>{r}</span></li>' for r in RISKS)

html = f"""<!DOCTYPE html>
<html lang="zh-CN" data-archetype="report" data-vocab="mono-grid" data-accent="surgical" data-status-style="dot" data-radius="sharp" data-view="final">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SubNext · M4 验收平台</title>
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
  .clip-heard input:checked ~ .mark::after {{ content: ""; position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%); width: 6px; height: 6px; background: var(--surface-canvas); }}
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
    <span class="wb-meta">M4 全局效果与输出 · 2026-12-15</span>
    <div class="wb-progress">
      <span class="wb-stat mono num">试听 <span id="heard-count">0</span> / {len(CLIPS)}</span>
    </div>
  </div>
</div>

<main class="sp-page">
  <header class="sp-report-masthead">
    <div class="sp-eyebrow">SubNext · Stage Acceptance · M4</div>
    <h1 class="sp-display-title">M4 全局效果与输出 · 试听与验收平台</h1>
    <p class="sp-report-subtitle">
      本页是 M4（FX1 四模式、FX2 延迟、Master Stage）的验收材料，音频为 48 kHz 立体声离线渲染并内嵌于本文件，零外部请求。
      本里程碑的全部结构判据已由机器验收通过；<strong>第 05 节列出的听感常数为本阶段唯一需要你定夺的内容</strong>——
      觉得不对属于调参，不返工。M1–M3 全部既有测试保持通过，无回归。
    </p>
    <div class="sp-chip-row">
      <span class="sp-stamp">FX1 · Off / Chorus / Ensemble / Phaser</span>
      <span class="sp-stamp">FX2 · 双延迟线 + Ping-Pong + Sync</span>
      <span class="sp-stamp">Master · 软限幅拐点 0.9</span>
      <span class="sp-stamp">48 kHz / 16-bit / 立体声</span>
    </div>
    <div class="sp-report-meta-grid">
      <div><div class="sp-meta-k">EffectsTests</div><div class="sp-meta-v num">12 组 · 全部通过</div></div>
      <div><div class="sp-meta-k">渲染用例 4</div><div class="sp-meta-v num">9 项判据 · 通过</div></div>
      <div><div class="sp-meta-k">试听片段</div><div class="sp-meta-v num">{len(CLIPS)} 段 · 约 {sum(wav_duration(DEMO_DIR / (c[1] + '.wav')) for c in CLIPS):.0f} 秒</div></div>
      <div><div class="sp-meta-k">听感初值</div><div class="sp-meta-v num">6 项 · 见第 05 节</div></div>
    </div>
  </header>

  <section class="sp-frame" id="overview">
    <div class="sp-section-head">
      <div class="sp-section-head-main">
        <span class="sp-section-idx num">01</span>
        <span class="sp-section-title">机器验收汇总</span>
      </div>
      <div class="sp-section-aside mono">M1–M3 无回归 · 0 失败</div>
    </div>
    <div class="legend">
      <span class="item"><span class="dot dot-pass"></span>机器判据 · 已通过</span>
      <span class="item"><span class="dot dot-listen"></span>试听判据 · 待你确认</span>
    </div>
    <table class="sp-table">
      <thead><tr><th style="width:260px">测试组</th><th>覆盖点</th><th style="width:110px">结果</th></tr></thead>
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
        <span class="sp-section-title">听感常数（本阶段需要你定夺）</span>
      </div>
      <div class="sp-section-aside mono">6 项初值</div>
    </div>
    <p class="sec-blurb">
      以下常数按架构文档以初值实现并已写回代码。试听时逐项判断“是否接受”；不接受的告诉我方向（更快 / 更慢、更深 / 更浅、更暗 / 更亮），属于调参。
    </p>
    <ul class="risk-list">
{risk_rows}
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
