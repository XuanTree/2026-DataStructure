(function () {
  const DS = window.DS || {};

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  function setBadge(text, cls) {
    const el = document.getElementById("qa-badge");
    if (!el) return;
    el.textContent = text;
    el.className = "badge " + (cls || "badge-slate");
  }

  function render(data) {
    const host = document.getElementById("qa-answer");
    if (!host) return;
    const entities = data.entities || [];
    const stocks = data.stocks || [];
    const answer = data.answer || "知识图谱中无相关内容";
    const found = data.found !== false && answer !== "知识图谱中无相关内容";

    const entityChips = entities.length
      ? '<div class="chip-list" style="margin-top:12px">' +
        entities
          .map(function (entity) {
            return (
              '<span class="chip"><b>实体</b> ' + DS.escapeHtml(entity) + "</span>"
            );
          })
          .join("") +
        "</div>"
      : "";

    const stockChips = stocks.length
      ? '<div class="chip-list" style="margin-top:10px">' +
        stocks
          .map(function (stock) {
            return (
              '<span class="chip"><b>股票</b> ' + DS.escapeHtml(stock) + "</span>"
            );
          })
          .join("") +
        "</div>"
      : "";

    host.innerHTML =
      '<div class="alert ' +
      (found ? "alert-success" : "alert-warn") +
      '"><span>' +
      (found ? "回答" : "未检索到") +
      "</span><div>" +
      DS.escapeHtml(answer) +
      "</div></div>" +
      '<div class="kv" style="margin-top:14px"><label>检索引擎</label><span>' +
      DS.escapeHtml(data.engine || "local-kg-retrieval") +
      "</span></div>" +
      entityChips +
      stockChips;

    setText("qa-note", found ? "已基于知识图谱生成回答。" : "知识图谱中无相关内容。");
    setBadge(found ? "已回答" : "无相关内容", found ? "badge-teal" : "badge-amber");
  }

  async function ask(event) {
    if (event) event.preventDefault();
    const input = document.getElementById("qa-question");
    const button = document.querySelector("#qa-form button[type=submit]");
    if (!input) return;
    const question = input.value.trim();
    if (!question) {
      DS.toast("请输入问题", "error");
      return;
    }
    DS.setLoading(button, true, "检索中");
    setBadge("检索中", "badge-slate");
    try {
      const data = await DS.post("/api/kg/qa", { question: question });
      render(data);
      DS.toast(
        data.found === false ? "知识图谱中无相关内容" : "回答已生成",
        data.found === false ? "warn" : "success"
      );
    } catch (err) {
      DS.toast("问答失败：" + err.message, "error");
      setText("qa-note", err.message);
      setBadge("请求失败", "badge-rose");
      const host = document.getElementById("qa-answer");
      if (host) {
        host.innerHTML =
          '<div class="alert alert-danger">' +
          DS.escapeHtml(err.message) +
          "</div>";
      }
    } finally {
      DS.setLoading(button, false);
    }
  }

  document.addEventListener("DOMContentLoaded", function () {
    const form = document.getElementById("qa-form");
    if (form) {
      form.addEventListener("submit", ask);
    }
    const clear = document.getElementById("qa-clear");
    if (clear) {
      clear.addEventListener("click", function () {
        const input = document.getElementById("qa-question");
        if (input) input.value = "";
        setText("qa-note", "等待提问。");
        setBadge("等待提问", "badge-slate");
        DS.showEmpty(
          document.getElementById("qa-answer"),
          "✦",
          "已清空。输入问题后重新提问。"
        );
      });
    }
    document.querySelectorAll("[data-question]").forEach(function (chip) {
      chip.addEventListener("click", function () {
        const input = document.getElementById("qa-question");
        if (input) input.value = chip.dataset.question || "";
        ask();
      });
    });
    ask();
  });
})();
