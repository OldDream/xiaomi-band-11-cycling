"use strict";

const metrics = {
  elapsed: { label: "运动时长", unit: "" },
  distance: { label: "里程", unit: "米" },
  instant: { label: "实时速度", unit: "km/h" },
  heart: { label: "心率", unit: "次/分" },
  calories: { label: "热量", unit: "千卡" },
  average: { label: "平均速度", unit: "km/h" },
};

const orderByPage = {
  swapped: {
    main: ["elapsed", "instant", "heart"],
    speed: ["distance", "calories", "average"],
  },
  stock: {
    main: ["elapsed", "distance", "heart"],
    speed: ["instant", "calories", "average"],
  },
};

const fixtures = {
  ride: { elapsed: "00:02:18", distance: "780", instant: "28.6", heart: "148", zone: 3, calories: "16", average: "20.3" },
  disconnected: { elapsed: "00:00:01", distance: "0", instant: "0.0", heart: "—", zone: 0, calories: "0", average: "0.0" },
};

const fixtureInput = document.querySelector("#fixture");
const layoutInputs = document.querySelectorAll('input[name="order"]');
const screens = document.querySelectorAll(".screen");
const template = document.querySelector("#metric-template");

function metricRow(key, values) {
  const metric = metrics[key];
  const row = template.content.firstElementChild.cloneNode(true);
  row.dataset.metric = key;
  row.querySelector("dt").textContent = metric.label;
  row.querySelector(".reading").textContent = values[key];
  const unit = row.querySelector(".unit");
  unit.textContent = metric.unit;
  unit.hidden = metric.unit === "";
  if (key === "heart") {
    const zones = row.querySelector(".heart-zones");
    zones.hidden = false;
    const activeZone = zones.children[values.zone - 1];
    activeZone?.classList.add("active");
    zones.setAttribute("aria-label", activeZone ? `心率区间 ${values.zone}` : "暂无心率区间");
  }
  return row;
}

function render() {
  const order = document.querySelector('input[name="order"]:checked').value;
  const values = fixtures[fixtureInput.value];
  for (const screen of screens) {
    const keys = orderByPage[order][screen.dataset.page];
    screen.querySelector(".metric-list").replaceChildren(...keys.map(key => metricRow(key, values)));
  }
}

fixtureInput.addEventListener("change", render);
for (const input of layoutInputs) input.addEventListener("change", render);
render();
