(function () {
  const DS = window.DS || {};

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  async function loadOverview() {
    try {
      const data = await DS.get("/api/overview");
      setText("stat-stocks", DS.formatNum(data.stockCount, 0));
      setText("stat-details", DS.formatNum(data.detailRowCount, 0));
      setText("stat-entities", DS.formatNum(data.entityCount, 0));
      setText("stat-triples", DS.formatNum(data.tripleCount, 0));
      setText(
        "stat-graph",
        DS.formatNum(data.kgNodeCount, 0) +
          " / " +
          DS.formatNum(data.kgEdgeCount, 0)
      );
      const range = data.dateRange || {};
      setText("stat-dates", (range.min || "-") + " ~ " + (range.max || "-"));
      setText("hero-stocks", DS.formatNum(data.stockCount, 0));
      setText("hero-details", DS.formatNum(data.detailRowCount, 0));
      setText("hero-entities", DS.formatNum(data.entityCount, 0));
      setText("hero-triples", DS.formatNum(data.tripleCount, 0));
      setText(
        "hero-dates",
        (range.min || "-") + " ~ " + (range.max || "-")
      );
      const badge = document.getElementById("data-dir-badge");
      if (badge) {
        badge.textContent = data.dataDir || "本地数据仓库";
        badge.title = data.dataDir || "";
      }
    } catch (err) {
      DS.toast("数据概览加载失败：" + err.message, "error");
    }
  }

  async function loadTypeDistribution() {
    const host = document.getElementById("type-bars");
    if (!host) return;
    try {
      const data = await DS.get("/api/kg/stats");
      const items = (data.entityTypes || []).filter(function (item) {
        return item.count > 0;
      });
      const max = Math.max.apply(
        null,
        items.map(function (item) {
          return item.count;
        })
      );
      host.innerHTML = items
        .map(function (item) {
          const width = max > 0 ? Math.max(4, (item.count / max) * 100) : 0;
          return (
            '<div class="bar-item">' +
            '<div class="metric-name"><span>' +
            DS.escapeHtml(item.name) +
            "</span></div>" +
            '<div class="bar-track"><div class="bar-fill" style="width:' +
            width.toFixed(1) +
            '%"></div></div>' +
            '<div class="metric-value">' +
            DS.formatNum(item.count, 0) +
            "</div></div>"
          );
        })
        .join("");
    } catch (err) {
      DS.showEmpty(host, "!", "实体分布加载失败：" + err.message);
    }
  }

  function heatColor(rate) {
    const intensity = Math.min(1, Math.abs(rate) / 6);
    if (rate > 0) {
      return "rgba(220, 38, 38, " + (0.38 + intensity * 0.52).toFixed(2) + ")";
    }
    if (rate < 0) {
      return "rgba(22, 163, 74, " + (0.38 + intensity * 0.52).toFixed(2) + ")";
    }
    return "rgba(100, 116, 139, 0.55)";
  }

  async function loadMarketSnapshot() {
    const summaryHost = document.getElementById("market-summary");
    const heatHost = document.getElementById("market-heatmap");
    if (!summaryHost || !heatHost) return;
    try {
      const data = await DS.get("/api/market/snapshot");
      setText("market-date", data.date || "-");
      const note = document.getElementById("market-snapshot-note");
      if (note) {
        note.textContent =
          "按成交量排序展示 " +
          (data.date || "最新交易日") +
          " 的 " +
          DS.formatNum(data.total, 0) +
          " 支股票涨跌，红色为上涨，绿色为下跌。";
      }
      summaryHost.innerHTML =
        '<div class="market-stat up"><span>上涨家数</span><b>' +
        DS.formatNum(data.up, 0) +
        "</b></div>" +
        '<div class="market-stat down"><span>下跌家数</span><b>' +
        DS.formatNum(data.down, 0) +
        "</b></div>" +
        '<div class="market-stat flat"><span>平盘家数</span><b>' +
        DS.formatNum(data.flat, 0) +
        "</b></div>" +
        '<div class="market-stat"><span>总成交量</span><b style="font-size:17px">' +
        DS.formatVolume(data.totalVolume) +
        "</b></div>" +
        '<div class="market-stat"><span>总成交额</span><b style="font-size:17px">' +
        DS.formatVolume(data.totalTurnover) +
        '</b></div><div class="market-stat"><span>图例</span><div class="heat-legend" style="margin-top:6px"><span><i style="background:#dc2626"></i>上涨</span><span><i style="background:#16a34a"></i>下跌</span><span><i style="background:#64748b"></i>平盘</span></div></div>';

      const items = data.items || [];
      heatHost.innerHTML = items
        .map(function (item) {
          const rate = Number(item.rate) || 0;
          const sign = rate > 0 ? "+" : "";
          const rateText = sign + (item.riseFallRate || "0") + "%";
          const title =
            item.indusName +
            " " +
            rateText +
            " · " +
            (item.industryCode || "-") +
            " " +
            (item.city || "-") +
            " · 成交量 " +
            DS.formatVolume(item.volume);
          return (
            '<div class="heat-tile" style="background:' +
            heatColor(rate) +
            '" title="' +
            DS.attr(title) +
            '"><span class="name">' +
            DS.escapeHtml(item.indusName) +
            '</span><span class="rate">' +
            DS.escapeHtml(rateText) +
            "</span></div>"
          );
        })
        .join("");
    } catch (err) {
      summaryHost.innerHTML =
        '<div class="empty-state" style="padding:22px"><div class="empty-icon">!</div><div>最新行情加载失败：' +
        DS.escapeHtml(err.message) +
        "</div></div>";
      heatHost.innerHTML = "";
    }
  }

  function goSearch(keyword) {
    const q = String(keyword || "").trim();
    if (!q) return;
    window.location.href = "/pages/search.html?keyword=" + encodeURIComponent(q);
  }

  function bindHeroSearch() {
    const form = document.getElementById("hero-search-form");
    const input = document.getElementById("hero-search-input");
    if (form && input) {
      form.addEventListener("submit", function (event) {
        event.preventDefault();
        goSearch(input.value);
      });
    }
    document.querySelectorAll(".hero-quick [data-keyword]").forEach(function (button) {
      button.addEventListener("click", function () {
        const keyword = button.dataset.keyword || "";
        if (input) input.value = keyword;
        goSearch(keyword);
      });
    });
  }

  document.addEventListener("DOMContentLoaded", function () {
    bindHeroSearch();
    loadOverview();
    loadMarketSnapshot();
    loadTypeDistribution();
  });
})();
