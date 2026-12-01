(function () {
  const DS = window.DS || {};

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  function setBadge(text, cls) {
    const el = document.getElementById("recommend-badge");
    if (!el) return;
    el.textContent = text;
    el.className = "badge " + (cls || "badge-slate");
  }

  function renderItem(item, index) {
    const triples = item.triples || [];
    const attrs = item.attributes || {};
    const tags = [
      attrs["位于城市"],
      attrs["属于行业二级类"],
      attrs["具有行业编码"],
      attrs["上市于"],
    ]
      .filter(Boolean)
      .map(function (value) {
        return '<span class="badge badge-slate">' + DS.escapeHtml(value) + "</span>";
      })
      .join("");

    const edgeHtml = triples
      .map(function (triple) {
        return (
          '<div class="kg-edge">' +
          '<span class="rel" style="color:' +
          DS.relationColor(triple.relation) +
          '">' +
          DS.escapeHtml(triple.relation) +
          "</span>" +
          '<span class="target">' +
          DS.escapeHtml(triple.tail) +
          "</span></div>"
        );
      })
      .join("");

    return (
      '<div class="feature-card" style="gap:10px">' +
      '<div style="display:flex;align-items:flex-start;justify-content:space-between;gap:10px">' +
      '<div><p class="muted" style="font-size:11px">推荐 ' +
      DS.formatNum(index + 1, 0) +
      '</p><h3 style="margin-top:4px">' +
      DS.escapeHtml(item.stock) +
      "</h3></div>" +
      '<span class="badge badge-teal">' +
      DS.formatNum(triples.length, 0) +
      " 条三元组</span>" +
      "</div>" +
      '<div class="chip-list">' +
      tags +
      "</div>" +
      '<div class="kg-edge-list">' +
      edgeHtml +
      "</div>" +
      "</div>"
    );
  }

  function renderResult(data) {
    const host = document.getElementById("recommend-result");
    if (!host) return;
    if (!data.found) {
      host.innerHTML =
        '<div class="alert alert-danger"><span>Entity not found</span><div>' +
        DS.escapeHtml(data.message || "Entity not found.") +
        "</div></div>";
      setBadge("实体不存在", "badge-rose");
      return;
    }
    if (!data.items || !data.items.length) {
      host.innerHTML =
        '<div class="alert alert-warn"><span>无推荐</span><div>' +
        DS.escapeHtml(data.message || "该实体未直接连接任何股票") +
        "</div></div>";
      setBadge("无推荐股票", "badge-amber");
      return;
    }
    host.innerHTML =
      '<div class="alert alert-success"><span>推荐完成</span><div>' +
      DS.escapeHtml(data.message || "") +
      "。属性顺序：主营业务、注册地址、城市、省份、行业二级类、行业大类、行业编码、上市交易所、所属机构。</div></div>" +
      '<div class="feature-grid" style="margin-top:14px">' +
      data.items
        .map(function (item, index) {
          return renderItem(item, index);
        })
        .join("") +
      "</div>";
    setBadge("推荐完成", "badge-teal");
  }

  async function runRecommend(event) {
    if (event) event.preventDefault();
    const input = document.getElementById("recommend-entity");
    const button = document.querySelector("#recommend-form button[type=submit]");
    if (!input) return;
    const entity = input.value.trim();
    if (!entity) {
      DS.toast("请输入实体名称", "error");
      return;
    }
    DS.setLoading(button, true, "推荐中");
    setBadge("查询中", "badge-slate");
    try {
      const data = await DS.post("/api/kg/recommend", { entity: entity });
      setText("recommend-found", data.found ? "存在" : "不存在");
      const foundEl = document.getElementById("recommend-found");
      if (foundEl) {
        foundEl.style.color = data.found ? "var(--ok)" : "var(--danger)";
      }
      setText("recommend-found-hint", data.message || "");
      setText("recommend-count", DS.formatNum(data.count, 0));
      setText("recommend-entity-label", entity);
      setText("recommend-message", data.message || "");
      renderResult(data);
      if (data.found) {
        DS.toast("推荐完成，共 " + data.count + " 支股票", "success");
      } else {
        DS.toast(data.message || "Entity not found.", "error");
      }
    } catch (err) {
      DS.toast("推荐失败：" + err.message, "error");
      const host = document.getElementById("recommend-result");
      if (host) {
        host.innerHTML =
          '<div class="alert alert-danger">' +
          DS.escapeHtml(err.message) +
          "</div>";
      }
      setBadge("查询失败", "badge-rose");
    } finally {
      DS.setLoading(button, false);
    }
  }

  async function loadEntityNames() {
    try {
      const data = await DS.get("/api/kg/entity-names");
      const list = document.getElementById("recommend-entity-list");
      if (!list) return;
      list.innerHTML = (data.items || [])
        .slice(0, 2000)
        .map(function (item) {
          return (
            '<option value="' +
            DS.attr(item.name) +
            '">' +
            DS.escapeHtml(item.typeName || "") +
            "</option>"
          );
        })
        .join("");
    } catch (err) {
      /* 自动补全失败不阻塞 */
    }
  }

  document.addEventListener("DOMContentLoaded", function () {
    loadEntityNames();
    const form = document.getElementById("recommend-form");
    if (form) {
      form.addEventListener("submit", runRecommend);
    }
    const clear = document.getElementById("recommend-clear");
    if (clear) {
      clear.addEventListener("click", function () {
        setText("recommend-found", "-");
        setText("recommend-count", "-");
        setText("recommend-entity-label", "-");
        setText("recommend-message", "等待执行");
        setBadge("等待执行", "badge-slate");
        DS.showEmpty(
          document.getElementById("recommend-result"),
          "★",
          "已清空。输入实体后重新生成推荐。"
        );
      });
    }
    document.querySelectorAll("[data-entity]").forEach(function (chip) {
      chip.addEventListener("click", function () {
        const input = document.getElementById("recommend-entity");
        if (input) input.value = chip.dataset.entity || "";
        runRecommend();
      });
    });
    runRecommend();
  });
})();
