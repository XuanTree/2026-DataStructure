(function () {
  const DS = window.DS || {};

  const METHOD_NOTES = {
    insert: "直接插入排序：按指定日期提取所有股票成交量，从小到大排序。",
    quick: "快速排序：筛选指定城市与日期的股票，按成交量从小到大排序。",
    heap: "堆排序：筛选指定行业编码与日期的股票，建立大根堆，输出成交量 Top3。",
    merge: "归并排序：按行业编码汇总每日成交量，再按成交量从小到大排序。",
  };

  const state = {
    meta: null,
  };

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  function setResultBadge(text, cls) {
    const badge = document.getElementById("sort-result-badge");
    if (!badge) return;
    badge.textContent = text;
    badge.className = "badge " + (cls || "badge-slate");
  }

  function fillSelect(select, items, valueKey, labelKey, selected) {
    if (!select) return;
    select.innerHTML = items
      .map(function (item) {
        const value = valueKey ? item[valueKey] : item;
        const label = labelKey ? item[labelKey] : item;
        return (
          '<option value="' +
          DS.attr(value) +
          '">' +
          DS.escapeHtml(label) +
          "</option>"
        );
      })
      .join("");
    if (selected !== undefined && selected !== null) {
      select.value = selected;
    }
  }

  function updateFieldVisibility() {
    const method = document.getElementById("sort-method");
    const value = method ? method.value : "insert";
    const showDate = value === "insert" || value === "quick" || value === "heap";
    const showCity = value === "quick";
    const showIndustry = value === "heap" || value === "merge";
    const dateField = document.getElementById("field-date");
    const cityField = document.getElementById("field-city");
    const industryField = document.getElementById("field-industry");
    if (dateField) dateField.style.display = showDate ? "" : "none";
    if (cityField) cityField.style.display = showCity ? "" : "none";
    if (industryField) industryField.style.display = showIndustry ? "" : "none";

    const order = document.getElementById("sort-order");
    const hint = document.getElementById("sort-order-hint");
    if (order && hint) {
      if (value === "heap") {
        order.textContent = "从大到小 · Top3";
        hint.textContent = "大根堆依次取最大记录";
      } else if (value === "merge") {
        order.textContent = "日期成交量升序";
        hint.textContent = "行业按日期汇总后排序";
      } else {
        order.textContent = "从小到大";
        hint.textContent = "成交量升序排列";
      }
    }
  }

  function renderRows(rows, method) {
    if (!rows || !rows.length) return "";
    const headers =
      "<th>排名</th><th>股票简称</th><th>英文名</th><th>行业编码</th><th>城市</th><th>日期</th><th>成交量</th>";
    const body = rows
      .map(function (row, index) {
        return (
          "<tr><td class=\"mono\">" +
          DS.formatNum(index + 1, 0) +
          "</td><td><strong>" +
          DS.escapeHtml(row.indusName) +
          "</strong></td><td>" +
          DS.escapeHtml(row.sname) +
          "</td><td><span class=\"badge badge-violet\">" +
          DS.escapeHtml(row.industryCode || "-") +
          "</span></td><td>" +
          DS.escapeHtml(row.city || "-") +
          "</td><td class=\"mono\">" +
          DS.escapeHtml(row.date) +
          "</td><td class=\"mono\">" +
          DS.formatVolume(row.volume) +
          "</td></tr>"
        );
      })
      .join("");
    const topClass = method === "heap" ? "badge-rose" : "badge-teal";
    return (
      '<div class="alert alert-' +
      (method === "heap" ? "warn" : "info") +
      '" style="margin-bottom:14px"><span>结果</span><div>共 ' +
      DS.formatNum(rows.length, 0) +
      " 条记录，按" +
      (method === "heap" ? "成交量从大到小" : "成交量从小到大") +
      "展示。</div></div>" +
      '<div class="table-wrap"><table><thead><tr>' +
      headers +
      "</tr></thead><tbody>" +
      body +
      "</tbody></table></div>" +
      '<div class="chip-list" style="margin-top:12px"><span class="chip"><b>方法</b> ' +
      DS.escapeHtml(method) +
      '</span><span class="chip"><b>记录数</b> ' +
      DS.formatNum(rows.length, 0) +
      '</span><span class="badge ' +
      topClass +
      '">排序完成</span></div>'
    );
  }

  function renderDaily(daily) {
    const wrap = document.getElementById("sort-daily-wrap");
    const host = document.getElementById("sort-daily");
    if (!wrap || !host) return;
    if (!daily || !daily.length) {
      wrap.style.display = "none";
      return;
    }
    wrap.style.display = "";
    const max = Math.max.apply(
      null,
      daily.map(function (item) {
        return Number(item.volume) || 0;
      })
    );
    host.innerHTML = daily
      .map(function (item) {
        const volume = Number(item.volume) || 0;
        const width = max > 0 ? Math.max(2, (volume / max) * 100) : 0;
        return (
          '<div class="bar-item">' +
          '<div class="metric-name"><span class="mono">' +
          DS.escapeHtml(item.date) +
          "</span></div>" +
          '<div class="bar-track"><div class="bar-fill alt" style="width:' +
          width.toFixed(1) +
          '%"></div></div>' +
          '<div class="metric-value">' +
          DS.formatVolume(volume) +
          "</div></div>"
        );
      })
      .join("");
  }

  async function runSort() {
    const methodEl = document.getElementById("sort-method");
    const dateEl = document.getElementById("sort-date");
    const cityEl = document.getElementById("sort-city");
    const industryEl = document.getElementById("sort-industry");
    const button = document.getElementById("sort-run");
    const method = methodEl ? methodEl.value : "insert";
    const body = {
      method: method,
      date: dateEl ? dateEl.value : "",
      city: cityEl ? cityEl.value : "",
      industry: industryEl ? industryEl.value : "",
    };
    DS.setLoading(button, true, "统计中");
    setResultBadge("统计中", "badge-slate");
    setText("sort-message", METHOD_NOTES[method] || "正在执行排序统计…");
    try {
      const data = await DS.post("/api/sort", body);
      const recordCount =
        data.count || (data.daily && data.daily.length) || 0;
      setText("sort-kcn", DS.formatNum(data.kcn, 0));
      setText("sort-rmn", DS.formatNum(data.rmn, 0));
      setText("sort-count", DS.formatNum(recordCount, 0));
      setText("sort-method-label", data.label || method);
      setText("sort-message", data.message || "统计完成");
      setResultBadge(data.message || "统计完成", "badge-teal");

      const host = document.getElementById("sort-result");
      if (data.rows && data.rows.length) {
        host.innerHTML = renderRows(data.rows, method);
      } else if (data.daily && data.daily.length) {
        host.innerHTML =
          '<div class="alert alert-info"><span>归并排序</span><div>已汇总 ' +
          DS.formatNum(data.daily.length, 0) +
          " 个日期。下方图表展示排序后的日期-成交量分布。</div></div>";
      } else {
        host.innerHTML =
          '<div class="alert alert-warn"><span>无结果</span><div>' +
          DS.escapeHtml(data.message || "没有符合条件的记录") +
          "</div></div>";
      }
      renderDaily(data.daily || []);
      DS.toast("统计完成：" + (data.label || method), "success");
    } catch (err) {
      setResultBadge("统计失败", "badge-rose");
      setText("sort-message", err.message);
      const host = document.getElementById("sort-result");
      if (host) {
        host.innerHTML =
          '<div class="alert alert-danger"><span>失败</span><div>' +
          DS.escapeHtml(err.message) +
          "</div></div>";
      }
      renderDaily([]);
      DS.toast("统计失败：" + err.message, "error");
    } finally {
      DS.setLoading(button, false);
    }
  }

  async function loadMeta() {
    const methodEl = document.getElementById("sort-method");
    const dateEl = document.getElementById("sort-date");
    const cityEl = document.getElementById("sort-city");
    const industryEl = document.getElementById("sort-industry");
    try {
      const meta = await DS.get("/api/meta");
      state.meta = meta;
      fillSelect(methodEl, meta.sortMethods || [], "id", "label", "insert");
      fillSelect(dateEl, meta.dates || [], null, null);
      if (meta.dates && meta.dates.length) dateEl.value = meta.dates[0];
      fillSelect(cityEl, meta.cities || [], null, null, "上海市");
      const industries = (meta.industries || []).map(function (item) {
        return {
          code: item.code,
          label: item.code + " · " + item.category + " / " + item.subCategory,
        };
      });
      fillSelect(industryEl, industries, "code", "label", "I65");
      updateFieldVisibility();
    } catch (err) {
      DS.toast("筛选条件加载失败：" + err.message, "error");
    }
  }

  document.addEventListener("DOMContentLoaded", async function () {
    await loadMeta();
    const form = document.getElementById("sort-form");
    const methodEl = document.getElementById("sort-method");
    if (methodEl) {
      methodEl.addEventListener("change", updateFieldVisibility);
    }
    if (form) {
      form.addEventListener("submit", function (event) {
        event.preventDefault();
        runSort();
      });
    }
    const reset = document.getElementById("sort-reset");
    if (reset) {
      reset.addEventListener("click", function () {
        const method = document.getElementById("sort-method");
        if (method) method.value = "insert";
        updateFieldVisibility();
        setText("sort-kcn", "-");
        setText("sort-rmn", "-");
        setText("sort-count", "-");
        setText("sort-message", "已重置条件。");
        setResultBadge("等待执行", "badge-slate");
        DS.showEmpty(
          document.getElementById("sort-result"),
          "⇅",
          "已重置。点击“执行统计”重新运行。"
        );
        renderDaily([]);
      });
    }
    runSort();
  });
})();
