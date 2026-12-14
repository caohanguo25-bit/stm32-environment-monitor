"use strict";

const chart = document.querySelector("#light-chart");
const sample = document.querySelector("#sample");
const readout = document.querySelector("#sample-readout");
const svgNamespace = "http://www.w3.org/2000/svg";
const thresholds = [2300, 2600];
const endTime = capture[capture.length - 1].seconds;
const voltages = capture.map(row => row.light_mv);
const floor = 500 * Math.floor(Math.min(...voltages, ...thresholds) / 500);
const ceiling = 500 * Math.ceil(Math.max(...voltages, ...thresholds) / 500);
let geometry;
let cursor;

function svgElement(parent, name, attributes, label) {
  const element = document.createElementNS(svgNamespace, name);
  for (const [key, value] of Object.entries(attributes)) {
    element.setAttribute(key, value);
  }
  if (label !== undefined) element.textContent = label;
  parent.append(element);
  return element;
}

function drawChart() {
  const width = Math.round(chart.getBoundingClientRect().width);
  if (width < 100 || (geometry && geometry.width === width)) return;
  const height = width < 520 ? 250 : 315;
  const left = 45;
  const right = width - 15;
  const top = 24;
  const bottom = height - 37;
  const x = seconds => left + (right - left) * seconds / endTime;
  const y = voltage => bottom - (bottom - top) * (voltage - floor) / (ceiling - floor);
  geometry = { width, left, right, top, bottom, x, y };
  chart.setAttribute("viewBox", `0 0 ${width} ${height}`);
  chart.setAttribute("height", height);
  chart.querySelector(".plot")?.remove();
  const plot = svgElement(chart, "g", { class: "plot" });

  for (let index = 0; index < capture.length - 1; index++) {
    if (capture[index].alarm === "ALARM") {
      const start = x(capture[index].seconds);
      svgElement(plot, "rect", {
        x: start, y: top, width: x(capture[index + 1].seconds) - start,
        height: bottom - top, fill: "#fcead0",
      });
    }
  }
  const axisFont = { fill: "#4a6259", "font-size": 11 };
  for (let tick = floor; tick <= ceiling; tick += 500) {
    const row = y(tick);
    svgElement(plot, "line", { x1: left, x2: right, y1: row, y2: row, stroke: "#dae6de" });
    svgElement(plot, "text", { ...axisFont, x: left - 7, y: row + 4, "text-anchor": "end" }, tick);
  }
  const tickStep = width < 520 ? 15 : 10;
  for (let tick = 0; tick <= endTime; tick += tickStep) {
    svgElement(plot, "text", { ...axisFont, x: x(tick), y: bottom + 17, "text-anchor": "middle" }, tick);
  }
  svgElement(plot, "text", { ...axisFont, x: left, y: 14 }, "mV");
  svgElement(plot, "text", { ...axisFont, x: right, y: height - 3, "text-anchor": "end" }, "接收时间（秒）");
  for (const threshold of thresholds) {
    const row = y(threshold);
    svgElement(plot, "line", { x1: left, x2: right, y1: row, y2: row, stroke: "#985318",
      "stroke-width": 1.3, "stroke-dasharray": "5 4" });
    svgElement(plot, "text", { ...axisFont, fill: "#82400d", x: right - 3, y: row - 5,
      "text-anchor": "end", stroke: "#fff", "stroke-width": 3, "paint-order": "stroke" }, threshold);
  }
  const points = capture.map(row => `${x(row.seconds)},${y(row.light_mv)}`).join(" ");
  svgElement(plot, "polyline", {
    points, fill: "none", stroke: "#174ae0", "stroke-width": 2.4, "stroke-linejoin": "round",
  });
  cursor = svgElement(plot, "g", { "aria-hidden": "true" });
  svgElement(cursor, "line", { y1: top, y2: bottom, stroke: "#879f92", "stroke-dasharray": "3 4" });
  svgElement(cursor, "circle", { r: 4.4, fill: "#174ae0", stroke: "#fff", "stroke-width": 2 });
  updateSample();
}

function updateSample() {
  if (!geometry) return;
  const selected = capture[Number(sample.value)];
  const position = geometry.x(selected.seconds);
  cursor.setAttribute("transform", `translate(${position},0)`);
  cursor.lastElementChild.setAttribute("cy", geometry.y(selected.light_mv));
  readout.textContent = `SEQ ${selected.seq} · ${selected.seconds.toFixed(1)} 秒 · ${selected.light_mv} mV · ${selected.alarm}`;
}

sample.addEventListener("input", updateSample);
chart.addEventListener("pointermove", event => {
  if (!geometry || event.pointerType === "touch") return;
  const pointer = event.clientX - chart.getBoundingClientRect().left;
  const seconds = endTime * (pointer - geometry.left) / (geometry.right - geometry.left);
  const closest = capture.reduce((best, row, index) =>
    Math.abs(row.seconds - seconds) < Math.abs(capture[best].seconds - seconds) ? index : best, 0);
  if (Number(sample.value) !== closest) {
    sample.value = closest;
    updateSample();
  }
});
new ResizeObserver(drawChart).observe(chart);
drawChart();
{
  const el = id => document.getElementById(id);
  const replay = el('replay');
  replay.max = capture.length - 1;
  const points = capture.map(row => [6+388*row.seconds/endTime,76-70*(row.light_mv-floor)/(ceiling-floor)]);
  el('trace').querySelector('polyline').setAttribute('points',points.join(' '));
  function renderReading(){
    const row = capture[+replay.value];
    const alarm = row.alarm === 'ALARM';
    el('seq').textContent = 'SEQ '+row.seq;
    el('mv').textContent = row.light_mv;
    el('temp').textContent = row.temperature_c+' °C';
    el('rh').textContent = row.humidity_percent+' % RH';
    el('led').textContent = alarm ? '暗光告警' : '光照正常';
    el('led').classList.toggle('on',alarm);
    el('elapsed').textContent = row.seconds.toFixed(1)+' / '+endTime.toFixed(1)+' 秒';
    replay.setAttribute('aria-valuetext',row.seconds.toFixed(1)+' 秒，'+row.light_mv+' 毫伏，'+el('led').textContent);
    const dot=el('trace').querySelector('circle');
    dot.setAttribute('cx',points[replay.value][0]);
    dot.setAttribute('cy',points[replay.value][1]);
  }
  replay.addEventListener('input',renderReading);
  renderReading();
}
