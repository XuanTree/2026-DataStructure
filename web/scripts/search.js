(function () {
  const DS = window.DS || {};

  const STRATEGY_NOTES = {
    sequential: "顺序表从头到尾依次比较英文名，ASL = (n+1)/2。",
    binary: "先按英文名冒泡排序，再折半查找，ASL 按判定树层数统计。",
    bst: "按原始顺序插入二叉排序树，ASL 等于各结点层数平均值。",
    btree: "3 阶 B 树，每个结点最多 2 个关键字，ASL 按关键字层数统计。",
    trie: "按英文名构建 128 叉字典树，支持前缀匹配，可能返回多支股票。",
    hash_open: "表长 400，散列函数对 397 取余，线性探测解决冲突。",
    hash_chain: "397 个桶，链地址法解决冲突，ASL 为链中位序平均值。",
  };

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  function stockSummary(stock) {
    const fields = [
      ["行业编码", stock.industryCode],
      ["行业大类", stock.category],
      ["上市交易所", stock.exchange],
      ["公司全称", stock.company],
      ["上市日期", stock.launchDate],
      ["省份 / 城市", (stock.province || "-") + " / " + (stock.city || "-")],
      ["主营业务", stock.mainBusiness],
    ];
    return (
      '<div class="detail-hero"><div><h2>' +
      DS.escapeHtml(stock.indusName) +
      "</h2><p>" +
      DS.escapeHtml(stock.sname || "") +
      " · " +
      DS.escapeHtml(stock.stockCode || "") +
      '</p><div class="tags">' +
      '<span class="badge badge-amber">' +
      DS.escapeHtml(stock.exchange || "-") +
      "</span>" +
      '<span class="badge badge-violet">' +
      DS.escapeHtml(stock.industryCode || "-") +
      "</span>" +
      '<span class="badge badge-teal">' +
      DS.escapeHtml(stock.city || "-") +
      "</span>" +
      '<span class="badge badge-blue">' +
      DS.formatNum(stock.detailCount, 0) +
      " 条行情</span>" +
      "</div></div></div>" +
      '<div class="kv-grid">' +
      fields
        .map(function (pair) {
          return (
            '<div class="kv"><label>' +
            DS.escapeHtml(pair[0]) +
            "</label><span>" +
            (pair[1] ? DS.escapeHtml(pair[1]) : '<span class="muted">-</span>') +
            "</span></div>"
          );
        })
        .join("") +
      "</div>"
    );
  }

  function renderMatches(data) {
    const host = document.getElementById("search-result");
    if (!host) return;
    if (!data.found) {
      host.innerHTML =
        '<div class="alert alert-danger"><span>查找失败</span><div>' +
        DS.escapeHtml(data.message || "未找到匹配的股票") +
        "</div></div>";
      return;
    }
    const matches = data.matches || [];
    if (!matches.length) {
      host.innerHTML =
        '<div class="alert alert-warn"><span>无结果</span><div>查找成功标记为真，但没有返回股票数据。</div></div>';
      return;
    }
    if (matches.length === 1) {
      host.innerHTML = stockSummary(matches[0]);
      return;
    }
    host.innerHTML =
      '<div class="alert alert-info" style="margin-bottom:14px"><span>多结果</span><div>该前缀共匹配 ' +
      DS.formatNum(matches.length, 0) +
      " 支股票，以下展示全部结果。</div></div>" +
      '<div class="scroll-box" style="max-height:520px"><div style="padding:10px">' +
      matches
        .map(function (stock, index) {
          return (
            '<div class="feature-card" style="margin-bottom:10px;padding:14px">' +
            '<div style="display:flex;justify-content:space-between;gap:12px;align-items:flex-start">' +
            "<div><h3>" +
            DS.formatNum(index + 1, 0) +
            ". " +
            DS.escapeHtml(stock.indusName) +
            "</h3><p>" +
            DS.escapeHtml(stock.sname) +
            " · " +
            DS.escapeHtml(stock.stockCode) +
            "</p></div>" +
            '<span class="badge badge-violet">' +
            DS.escapeHtml(stock.industryCode || "-") +
            "</span>" +
            "</div>" +
            '<div class="chip-list">' +
            '<span class="chip"><b>交易所</b> ' +
            DS.escapeHtml(stock.exchange || "-") +
            "</span>" +
            '<span class="chip"><b>城市</b> ' +
            DS.escapeHtml(stock.city || "-") +
            "</span>" +
            '<span class="chip"><b>公司</b> ' +
            DS.escapeHtml(stock.company || "-") +
            "</span>" +
            "</div></div>"
          );
        })
        .join("") +
      "</div></div>";
  }

  function renderMetrics(items) {
    const host = document.getElementById("metric-bars");
    if (!host) return;
    if (!items || !items.length) {
      DS.showEmpty(host, "∅", "暂无 ASL 数据");
      return;
    }
    const max = Math.max.apply(
      null,
      items.map(function (item) {
        return Number(item.asl) || 0;
      })
    );
    host.innerHTML = items
      .map(function (item) {
        const asl = Number(item.asl) || 0;
        const width = max > 0 ? Math.max(2, (asl / max) * 100) : 0;
        return (
          '<div class="metric-row">' +
          '<div class="metric-name"><span class="badge badge-slate">' +
          DS.escapeHtml(item.label) +
          "</span></div>" +
          '<div class="metric-track"><div class="metric-fill" style="width:' +
          width.toFixed(1) +
          '%"></div></div>' +
          '<div class="metric-value">' +
          asl.toFixed(2) +
          "</div></div>"
        );
      })
      .join("");
  }

  async function loadMetrics(keyword) {
    const note = document.getElementById("metric-note");
    if (note) {
      note.textContent =
        "基于同一批 300 支股票计算" +
        (keyword ? "，本次查询键：" + keyword : "") +
        "。";
    }
    try {
      const data = await DS.get("/api/search/metrics", { keyword: keyword || "" });
      renderMetrics(data.items || []);
    } catch (err) {
      const host = document.getElementById("metric-bars");
      DS.showEmpty(host, "!", "ASL 计算失败：" + err.message);
    }
  }

  async function runSearch() {
    const strategyEl = document.getElementById("search-strategy");
    const keywordEl = document.getElementById("search-keyword");
    const button = document.querySelector("#search-form button[type=submit]");
    const strategy = strategyEl ? strategyEl.value : "sequential";
    const keyword = keywordEl ? keywordEl.value.trim() : "";
    if (!keyword) {
      DS.toast("请输入股票英文名或前缀", "error");
      return;
    }
    DS.setLoading(button, true, "查找中");
    const badge = document.getElementById("search-result-badge");
    if (badge) {
      badge.textContent = "查找中";
      badge.className = "badge badge-slate";
    }
    try {
      const data = await DS.post("/api/search", {
        strategy: strategy,
        keyword: keyword,
      });
      setText("search-found", data.found ? "成功" : "失败");
      const foundEl = document.getElementById("search-found");
      if (foundEl) {
        foundEl.style.color = data.found ? "var(--ok)" : "var(--danger)";
      }
      setText("search-found-hint", data.label || "-");
      setText("search-asl", Number(data.asl || 0).toFixed(2));
      setText("search-comparisons", DS.formatNum(data.comparisons, 0));
      let positionText;
      if (data.strategy === "trie") {
        positionText = DS.formatNum(data.matchCount || 0, 0);
      } else if (data.found && Number(data.position) < 0) {
        positionText = "已命中";
      } else {
        positionText = DS.formatNum(data.position, 0);
      }
      setText("search-position", positionText);
      renderMatches(data);
      if (badge) {
        badge.textContent = data.found ? "查找成功" : "查找失败";
        badge.className = "badge " + (data.found ? "badge-teal" : "badge-rose");
      }
      const note = document.getElementById("search-result-note");
      if (note) {
        note.textContent =
          (STRATEGY_NOTES[data.strategy] || "") +
          (data.found
            ? " 本次比较 " + DS.formatNum(data.comparisons, 0) + " 次。"
            : " " + (data.message || ""));
      }
      await loadMetrics(keyword);
    } catch (err) {
      DS.toast("查找失败：" + err.message, "error");
      renderMatches({ found: false, message: err.message });
      if (badge) {
        badge.textContent = "请求失败";
        badge.className = "badge badge-rose";
      }
    } finally {
      DS.setLoading(button, false);
    }
  }

  async function loadStrategies() {
    const select = document.getElementById("search-strategy");
    if (!select) return;
    try {
      const meta = await DS.get("/api/meta");
      select.innerHTML = (meta.searchStrategies || [])
        .map(function (item) {
          return (
            '<option value="' +
            DS.attr(item.id) +
            '">' +
            DS.escapeHtml(item.label) +
            "</option>"
          );
        })
        .join("");
      select.value = "sequential";
    } catch (err) {
      select.innerHTML = '<option value="sequential">顺序查找</option>';
    }
  }

  async function loadNames() {
    try {
      const data = await DS.get("/api/stocks", { offset: 0, limit: 500 });
      const list = document.getElementById("english-name-list");
      if (!list) return;
      list.innerHTML = (data.items || [])
        .map(function (item) {
          return (
            '<option value="' +
            DS.attr(item.sname) +
            '">' +
            DS.escapeHtml(item.indusName) +
            "</option>"
          );
        })
        .join("");
    } catch (err) {
      /* 忽略自动补全错误 */
    }
  }

  document.addEventListener("DOMContentLoaded", async function () {
    await loadStrategies();
    loadNames();

    const form = document.getElementById("search-form");
    if (form) {
      form.addEventListener("submit", function (event) {
        event.preventDefault();
        runSearch();
      });
    }

    const clear = document.getElementById("search-clear");
    if (clear) {
      clear.addEventListener("click", function () {
        const keyword = document.getElementById("search-keyword");
        if (keyword) keyword.value = "";
        setText("search-found", "-");
        setText("search-asl", "-");
        setText("search-comparisons", "-");
        setText("search-position", "-");
        const host = document.getElementById("search-result");
        DS.showEmpty(host, "⌕", "已清空。输入英文名后重新查找。");
      });
    }

    document.querySelectorAll(".example-chip").forEach(function (chip) {
      chip.addEventListener("click", function () {
        const keyword = document.getElementById("search-keyword");
        if (keyword) keyword.value = chip.dataset.key || "";
        if ((chip.dataset.key || "").indexOf(" ") < 0) {
          const select = document.getElementById("search-strategy");
          if (select) select.value = "trie";
        }
        runSearch();
      });
    });

    const keyword = document.getElementById("search-keyword");
    const params = new URLSearchParams(window.location.search);
    const initialKeyword = params.get("keyword");
    if (keyword) keyword.value = initialKeyword || "Espressif Technology";
    runSearch();
  });
})();
