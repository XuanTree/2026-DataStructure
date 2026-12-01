(function () {
  const DS = (window.DS = window.DS || {});

  DS.api = async function (path, options) {
    const res = await fetch(path, options || {});
    const text = await res.text();
    let data = null;
    try {
      data = text ? JSON.parse(text) : {};
    } catch (err) {
      throw new Error("接口返回非 JSON：" + text.slice(0, 180));
    }
    if (!res.ok) {
      throw new Error((data && data.message) || "HTTP " + res.status);
    }
    return data;
  };

  DS.get = function (path, params) {
    const query = new URLSearchParams();
    Object.entries(params || {}).forEach(function ([key, value]) {
      if (value !== undefined && value !== null && value !== "") {
        query.set(key, value);
      }
    });
    const qs = query.toString();
    return DS.api(path + (qs ? "?" + qs : ""));
  };

  DS.post = function (path, body) {
    return DS.api(path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body || {}),
    });
  };

  DS.escapeHtml = function (value) {
    const AMP = String.fromCharCode(38);
    const LT = AMP + "lt;";
    const GT = AMP + "gt;";
    const QUOT = AMP + "quot;";
    const APOS = AMP + "#39;";
    return String(value === undefined || value === null ? "" : value)
      .replaceAll(AMP, AMP + "amp;")
      .replaceAll("<", LT)
      .replaceAll(">", GT)
      .replaceAll('"', QUOT)
      .replaceAll("'", APOS);
  };

  DS.attr = function (value) {
    return DS.escapeHtml(value).replaceAll("\n", " ");
  };

  DS.formatNum = function (value, digits) {
    const n = Number(value);
    if (!Number.isFinite(n)) return "-";
    return n.toLocaleString("zh-CN", {
      minimumFractionDigits: digits || 0,
      maximumFractionDigits: digits || 0,
    });
  };

  DS.formatVolume = function (value) {
    const n = Number(value);
    if (!Number.isFinite(n)) return "-";
    if (Math.abs(n) >= 1e8) return (n / 1e8).toFixed(2) + " 亿";
    if (Math.abs(n) >= 1e4) return (n / 1e4).toFixed(2) + " 万";
    return DS.formatNum(n, 0);
  };

  DS.qs = function (selector, root) {
    return (root || document).querySelector(selector);
  };

  DS.qsa = function (selector, root) {
    return Array.from((root || document).querySelectorAll(selector));
  };

  DS.debounce = function (fn, wait) {
    let timer = null;
    return function () {
      const args = arguments;
      clearTimeout(timer);
      timer = setTimeout(function () {
        fn.apply(null, args);
      }, wait || 250);
    };
  };

  DS.setLoading = function (button, loading, loadingText) {
    if (!button) return;
    if (loading) {
      button.dataset.originalText = button.textContent;
      button.disabled = true;
      button.innerHTML =
        '<span class="spinner"></span> ' +
        DS.escapeHtml(loadingText || "处理中…");
    } else {
      button.disabled = false;
      button.innerHTML =
        button.dataset.originalText || button.textContent || "提交";
    }
  };

  DS.showEmpty = function (container, icon, text) {
    if (!container) return;
    container.innerHTML =
      '<div class="empty-state"><div class="empty-icon">' +
      DS.escapeHtml(icon || "∅") +
      "</div><div>" +
      DS.escapeHtml(text || "暂无数据") +
      "</div></div>";
  };

  DS.badgeClass = function (type) {
    const map = {
      "股票简称": "badge-teal",
      "机构": "badge-blue",
      "上市交易所": "badge-amber",
      "行业编码": "badge-violet",
      "行业大类": "badge-blue",
      "行业二级类": "badge-slate",
      "省份": "badge-amber",
      "城市": "badge-teal",
      "地址": "badge-slate",
      "主营业务": "badge-violet",
    };
    return map[type] || "badge-slate";
  };

  // 关系配色，供知识图谱与推荐共用
  DS.relationColor = function (relation) {
    const palette = {
      "所属机构": "#2563eb",
      "上市于": "#d97706",
      "具有行业编码": "#7c3aed",
      "属于行业大类": "#0f766e",
      "属于行业二级类": "#0891b2",
      "位于省份": "#be123c",
      "位于城市": "#db2777",
      "具有注册地址": "#64748b",
      "主营业务为": "#9333ea",
    };
    return palette[relation] || "#64748b";
  };

  DS.entityColor = function (type) {
    const palette = [
      "#2563eb",
      "#0f766e",
      "#d97706",
      "#7c3aed",
      "#be123c",
      "#0891b2",
      "#c2410c",
      "#db2777",
      "#64748b",
      "#059669",
    ];
    return palette[(Number(type) + palette.length) % palette.length];
  };
})();
