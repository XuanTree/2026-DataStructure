(function () {
  const DS = window.DS || {};

  const state = {
    offset: 0,
    limit: 12,
    keyword: "",
    total: 0,
    selectedCode: null,
  };

  const FIELDS = [
    ["stockCode", "股票代码"],
    ["indusName", "股票简称"],
    ["sname", "英文名"],
    ["company", "机构名称"],
    ["exchange", "上市交易所"],
    ["industryCode", "行业编码"],
    ["category", "行业大类"],
    ["subCategory", "行业二级类"],
    ["launchDate", "上市日期"],
    ["province", "省份"],
    ["city", "城市"],
    ["legalPerson", "法人"],
    ["address", "地址"],
    ["url", "网址"],
    ["email", "邮箱"],
    ["phone", "电话"],
    ["mainBusiness", "主营业务"],
    ["businessScope", "经营范围"],
  ];

  function stockBadges(stock) {
    const tags = [];
    if (stock.exchange) tags.push('<span class="badge badge-amber">' + DS.escapeHtml(stock.exchange) + "</span>");
    if (stock.industryCode) tags.push('<span class="badge badge-violet">' + DS.escapeHtml(stock.industryCode) + "</span>");
    if (stock.city) tags.push('<span class="badge badge-teal">' + DS.escapeHtml(stock.city) + "</span>");
    if (stock.province) tags.push('<span class="badge badge-slate">' + DS.escapeHtml(stock.province) + "</span>");
    if (stock.detailCount !== undefined) tags.push('<span class="badge badge-blue">' + DS.formatNum(stock.detailCount, 0) + " 条行情</span>");
    return tags.join("");
  }

  function rateClass(value) {
    const n = parseFloat(value);
    if (!Number.isFinite(n) || n === 0) return "muted";
    return n > 0 ? "text-up" : "text-down";
  }

  function rateText(value) {
    const n = parseFloat(value);
    if (!Number.isFinite(n)) return DS.escapeHtml(value);
    return (n > 0 ? "+" : "") + DS.escapeHtml(value);
  }

  function renderStockDetail(stock, compact) {
    const limit = compact ? 16 : 80;
    const detailRows = (stock.detail || []).slice(0, limit);
    const kv = FIELDS.map(function (pair) {
      const value = stock[pair[0]];
      return (
        '<div class="kv"><label>' +
        DS.escapeHtml(pair[1]) +
        "</label><span>" +
        (value ? DS.escapeHtml(value) : '<span class="muted">-</span>') +
        "</span></div>"
      );
    }).join("");

    const table =
      detailRows.length === 0
        ? '<div class="empty-state" style="margin-top:14px"><div class="empty-icon">∅</div><div>该股票没有每日行情记录。</div></div>'
        : '<div class="table-wrap" style="margin-top:14px"><table><thead><tr>' +
          "<th>日期</th><th>开盘</th><th>收盘</th><th>最高</th><th>最低</th>" +
          "<th>成交量</th><th>成交额</th><th>换手率</th><th>涨跌幅</th><th>涨跌额</th>" +
          "</tr></thead><tbody>" +
          detailRows
            .map(function (row) {
              return (
                "<tr><td class=\"mono\">" +
                DS.escapeHtml(row.date) +
                "</td><td>" +
                DS.formatNum(row.open, 3) +
                "</td><td>" +
                DS.formatNum(row.close, 3) +
                "</td><td>" +
                DS.formatNum(row.high, 3) +
                "</td><td>" +
                DS.formatNum(row.low, 3) +
                "</td><td>" +
                DS.formatVolume(row.volume) +
                "</td><td>" +
                DS.formatVolume(row.turnover) +
                "</td><td>" +
                DS.escapeHtml(row.changeRate) +
                "</td><td class=\"" +
                rateClass(row.riseFallRate) +
                "\">" +
                rateText(row.riseFallRate) +
                "</td><td class=\"" +
                rateClass(row.riseFallAmount) +
                "\">" +
                rateText(DS.formatNum(row.riseFallAmount, 3)) +
                "</td></tr>"
              );
            })
            .join("") +
          "</tbody></table></div>" +
          (stock.detailCount > limit
            ? '<p class="section-note" style="margin-top:8px"><span class="badge badge-slate">提示</span> 为保持页面流畅，仅展示前 ' +
              limit +
              " 条行情，共 " +
              DS.formatNum(stock.detailCount, 0) +
              " 条。</p>"
            : "");

    return (
      '<div class="detail-hero"><div><h2>' +
      DS.escapeHtml(stock.indusName || "-") +
      "</h2><p>" +
      DS.escapeHtml(stock.sname || "") +
      " · " +
      DS.escapeHtml(stock.stockCode || "") +
      '</p><div class="tags">' +
      stockBadges(stock) +
      "</div></div></div>" +
      '<div class="kv-grid">' +
      kv +
      "</div>" +
      table
    );
  }

  function setActionResult(html, badgeText, badgeClass, note) {
    const host = document.getElementById("action-result");
    if (host) host.innerHTML = html;
    const badge = document.getElementById("action-result-badge");
    if (badge) {
      badge.textContent = badgeText;
      badge.className = "badge " + (badgeClass || "badge-slate");
    }
    const noteEl = document.getElementById("action-result-note");
    if (noteEl && note) noteEl.textContent = note;
  }

  async function loadNames() {
    try {
      const data = await DS.get("/api/stocks", { offset: 0, limit: 500 });
      const list = document.getElementById("stock-name-list");
      if (!list) return;
      list.innerHTML = (data.items || [])
        .map(function (item) {
          return (
            '<option value="' +
            DS.attr(item.indusName) +
            '">' +
            DS.escapeHtml(item.sname) +
            "</option>"
          );
        })
        .join("");
    } catch (err) {
      /* 自动补全失败不影响主流程 */
    }
  }

  function renderTable(items) {
    const body = document.getElementById("stock-table-body");
    if (!body) return;
    if (!items.length) {
      body.innerHTML = '<tr><td colspan="7" class="table-empty">没有匹配的股票。</td></tr>';
      return;
    }
    body.innerHTML = items
      .map(function (item, index) {
        const pos = state.offset + index + 1;
        return (
          '<tr data-code="' +
          DS.attr(item.stockCode) +
          '" class="' +
          (state.selectedCode === item.stockCode ? "selected" : "") +
          '">' +
          '<td class="mono">' +
          pos +
          "</td>" +
          "<td><strong>" +
          DS.escapeHtml(item.indusName) +
          "</strong></td>" +
          "<td>" +
          DS.escapeHtml(item.sname) +
          "</td>" +
          '<td><span class="badge badge-violet">' +
          DS.escapeHtml(item.industryCode || "-") +
          "</span></td>" +
          "<td>" +
          DS.escapeHtml(item.city || "-") +
          "</td>" +
          "<td>" +
          DS.formatNum(item.detailCount, 0) +
          "</td>" +
          '<td><button class="btn btn-sm" data-view="' +
          DS.attr(item.stockCode) +
          '">查看</button></td>' +
          "</tr>"
        );
      })
      .join("");
  }

  async function loadList() {
    const body = document.getElementById("stock-table-body");
    if (body) {
      body.innerHTML = '<tr><td colspan="7" class="table-empty">正在加载股票顺序表…</td></tr>';
    }
    try {
      const data = await DS.get("/api/stocks", {
        offset: state.offset,
        limit: state.limit,
        keyword: state.keyword,
      });
      state.total = data.total || 0;
      renderTable(data.items || []);
      const countEl = document.getElementById("stock-count");
      if (countEl) countEl.textContent = "共 " + DS.formatNum(state.total, 0) + " 支";
      const range = document.getElementById("stock-range");
      if (range) {
        if (state.total === 0) {
          range.textContent = "0 / 0";
        } else {
          range.textContent =
            state.offset + 1 +
            " - " +
            Math.min(state.offset + state.limit, state.total) +
            " / " +
            state.total;
        }
      }
      const page = Math.floor(state.offset / state.limit) + 1;
      const pageLabel = document.getElementById("page-label");
      if (pageLabel) pageLabel.textContent = "第 " + page + " 页";
    } catch (err) {
      DS.showEmpty(body, "!", "股票列表加载失败：" + err.message);
      DS.toast("股票列表加载失败：" + err.message, "error");
    }
  }

  async function loadDetail(code) {
    state.selectedCode = code;
    const host = document.getElementById("stock-detail");
    if (host) {
      host.innerHTML =
        '<div class="card-header"><div><h3>股票详情</h3><p>正在加载…</p></div></div>' +
        '<div class="empty-state"><div class="empty-icon"><span class="spinner"></span></div><div>正在读取股票信息与每日行情…</div></div>';
    }
    try {
      const data = await DS.get("/api/stock", {
        code: code,
        detail: 1,
        limit: 80,
      });
      if (!data.ok) throw new Error(data.message || "未找到股票");
      if (host) {
        host.innerHTML =
          '<div class="card-header"><div><h3>股票详情</h3><p>数据来自 stocks.txt 与 detail/' +
          DS.escapeHtml(code) +
          ".txt</p></div>" +
          '<span class="badge badge-teal">' +
          DS.formatNum(data.stock.detailCount, 0) +
          " 条行情</span></div>" +
          renderStockDetail(data.stock, false);
      }
      await loadList();
    } catch (err) {
      if (host) {
        host.innerHTML =
          '<div class="card-header"><div><h3>股票详情</h3><p>加载失败</p></div></div>' +
          '<div class="empty-state"><div class="empty-icon">!</div><div>' +
          DS.escapeHtml(err.message) +
          "</div></div>";
      }
    }
  }

  function bindTable() {
    const body = document.getElementById("stock-table-body");
    if (!body) return;
    body.addEventListener("click", function (event) {
      const button = event.target.closest("[data-view]");
      if (button) {
        loadDetail(button.dataset.view);
        return;
      }
      const row = event.target.closest("tr[data-code]");
      if (row) {
        loadDetail(row.dataset.code);
      }
    });
  }

  function bindForms() {
    const posForm = document.getElementById("pos-form");
    if (posForm) {
      posForm.addEventListener("submit", async function (event) {
        event.preventDefault();
        const input = document.getElementById("pos-input");
        const pos = Number(input.value);
        const button = posForm.querySelector("button[type=submit]");
        if (!Number.isInteger(pos) || pos < 1 || pos > 300) {
          DS.toast("位序必须是 1 到 300 之间的整数", "error");
          return;
        }
        DS.setLoading(button, true, "输出中");
        try {
          const data = await DS.post("/api/stock/print", { pos: pos });
          if (!data.ok) throw new Error(data.message || "输出失败");
          setActionResult(
            renderStockDetail(data.stock, false),
            "第 1 关成功",
            "badge-teal",
            "顺序表中第 " + pos + " 支股票的全部信息。"
          );
          DS.toast("已输出第 " + pos + " 支股票", "success");
        } catch (err) {
          setActionResult(
            '<div class="alert alert-danger">' + DS.escapeHtml(err.message) + "</div>",
            "操作失败",
            "badge-rose",
            "第 1 关输出失败"
          );
          DS.toast(err.message, "error");
        } finally {
          DS.setLoading(button, false);
        }
      });
    }

    const deleteForm = document.getElementById("delete-form");
    if (deleteForm) {
      deleteForm.addEventListener("submit", async function (event) {
        event.preventDefault();
        const nameEl = document.getElementById("delete-name");
        const name = nameEl.value.trim();
        const button = deleteForm.querySelector("button[type=submit]");
        if (!name) {
          DS.toast("请输入股票简称", "error");
          return;
        }
        if (!window.confirm("确定删除股票「" + name + "」吗？")) return;
        DS.setLoading(button, true, "删除中");
        try {
          const data = await DS.post("/api/stock/delete", { name: name });
          if (!data.ok) throw new Error(data.message || "删除失败");
          setActionResult(
            '<div class="alert alert-success" style="margin-bottom:14px">' +
              DS.escapeHtml(data.message) +
              "<br>新文件：" +
              DS.escapeHtml(data.newStocksPath) +
              "</div>" +
              renderStockDetail(data.deleted, false),
            "第 2 关成功",
            "badge-rose",
            "被删除股票的全部信息，剩余 " + data.remaining + " 支股票。"
          );
          DS.toast(data.message, "success");
          nameEl.value = "";
          if (state.selectedCode === data.deleted.stockCode) {
            state.selectedCode = null;
          }
          state.offset = 0;
          await loadList();
        } catch (err) {
          setActionResult(
            '<div class="alert alert-danger">' + DS.escapeHtml(err.message) + "</div>",
            "删除失败",
            "badge-rose",
            "第 2 关删除失败"
          );
          DS.toast(err.message, "error");
        } finally {
          DS.setLoading(button, false);
        }
      });
    }

    const modifyForm = document.getElementById("modify-form");
    if (modifyForm) {
      modifyForm.addEventListener("submit", async function (event) {
        event.preventDefault();
        const nameEl = document.getElementById("modify-name");
        const companyEl = document.getElementById("modify-company");
        const name = nameEl.value.trim();
        const company = companyEl.value.trim();
        const button = modifyForm.querySelector("button[type=submit]");
        if (!name || !company) {
          DS.toast("请输入股票简称与新的公司全称", "error");
          return;
        }
        DS.setLoading(button, true, "保存中");
        try {
          const data = await DS.post("/api/stock/modify", {
            name: name,
            company: company,
          });
          if (!data.ok) throw new Error(data.message || "修改失败");
          setActionResult(
            '<div class="alert alert-success" style="margin-bottom:14px">' +
              DS.escapeHtml(data.message) +
              "<br>新文件：" +
              DS.escapeHtml(data.newStocksPath) +
              "</div>" +
              renderStockDetail(data.modified, false),
            "第 3 关成功",
            "badge-violet",
            "修改后的股票信息已写入 new_stocks.txt。"
          );
          DS.toast(data.message, "success");
          await loadList();
          if (state.selectedCode === data.modified.stockCode) {
            await loadDetail(state.selectedCode);
          }
        } catch (err) {
          setActionResult(
            '<div class="alert alert-danger">' + DS.escapeHtml(err.message) + "</div>",
            "修改失败",
            "badge-violet",
            "第 3 关修改失败"
          );
          DS.toast(err.message, "error");
        } finally {
          DS.setLoading(button, false);
        }
      });
    }
  }

  function bindListControls() {
    const search = document.getElementById("stock-search");
    if (search) {
      search.addEventListener(
        "input",
        DS.debounce(function () {
          state.keyword = search.value.trim();
          state.offset = 0;
          loadList();
        }, 260)
      );
    }
    const refresh = document.getElementById("stock-refresh");
    if (refresh) {
      refresh.addEventListener("click", function () {
        loadList();
      });
    }
    const prev = document.getElementById("prev-page");
    if (prev) {
      prev.addEventListener("click", function () {
        if (state.offset > 0) {
          state.offset = Math.max(0, state.offset - state.limit);
          loadList();
        }
      });
    }
    const next = document.getElementById("next-page");
    if (next) {
      next.addEventListener("click", function () {
        if (state.offset + state.limit < state.total) {
          state.offset += state.limit;
          loadList();
        }
      });
    }
  }

  document.addEventListener("DOMContentLoaded", function () {
    bindTable();
    bindForms();
    bindListControls();
    loadNames();
    loadList();
  });
})();
