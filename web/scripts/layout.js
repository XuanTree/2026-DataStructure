(function () {
  const DS = (window.DS = window.DS || {});

  const NAV = [
    { id: "home", href: "/", label: "总览" },
    { id: "manage", href: "/pages/manage.html", label: "股票管理" },
    { id: "search", href: "/pages/search.html", label: "查找" },
    { id: "sort", href: "/pages/sort.html", label: "统计" },
    { id: "kg", href: "/pages/kg.html", label: "知识图谱" },
    { id: "recommend", href: "/pages/recommend.html", label: "推荐" },
    { id: "qa", href: "/pages/qa.html", label: "智能问答" },
    { id: "about", href: "/pages/about.html", label: "说明" },
  ];

  const PAGE_META = {
    home: { title: "系统总览", subtitle: "股票信息管理与智能分析系统 · 本地网页验收" },
    manage: { title: "股票信息管理", subtitle: "第 1-3 关：顺序表存储、删除与修改" },
    search: { title: "多策略股票信息查找", subtitle: "第 4-10 关：7 种查找策略与 ASL 对比" },
    sort: { title: "股票成交量统计", subtitle: "第 11-14 关：4 种排序算法与 KCN / RMN" },
    kg: { title: "股票知识图谱", subtitle: "第 17-19 关：实体识别、关系抽取与邻接表构建" },
    recommend: { title: "基于知识图谱的股票推荐", subtitle: "第 20 关：按实体推荐直接相连的股票" },
    qa: { title: "股票智能问答", subtitle: "第 21 关（选做）：知识图谱检索增强问答" },
    about: { title: "项目说明", subtitle: "技术栈、目录结构与运行方式" },
  };

  function renderSidebar(pageId) {
    const host = document.getElementById("sidebar");
    if (!host) return;
    const links = NAV.map(function (item) {
      return (
        '<a class="nav-link' +
        (item.id === pageId ? " active" : "") +
        '" href="' +
        item.href +
        '"><span class="nav-text"><span>' +
        item.label +
        "</span></span></a>"
      );
    }).join("");

    host.innerHTML =
      '<a class="brand" href="/">' +
      '<div class="brand-mark">DS</div>' +
      '<div class="brand-copy"><strong>股票信息管理</strong><small>DATA STRUCTURE · 2025</small></div>' +
      "</a>" +
      '<nav class="nav">' +
      links +
      "</nav>";
  }

  function renderTopbar(pageId) {
    const host = document.getElementById("topbar");
    if (!host) return;
    const meta = PAGE_META[pageId] || PAGE_META.home;
    host.innerHTML =
      '<div class="page-heading"><h1>' +
      DS.escapeHtml(meta.title) +
      "</h1><p>" +
      DS.escapeHtml(meta.subtitle) +
      "</p></div>" +
      '<div class="topbar-right">' +
      '<span class="status-pill"><span class="dot"></span><span id="data-status">数据加载中…</span></span>' +
      '<span class="status-pill" id="data-range">行情区间 —</span>' +
      '<button class="btn btn-sm" id="reload-data">重新加载</button>' +
      "</div>";

    const reloadBtn = document.getElementById("reload-data");
    if (reloadBtn) {
      reloadBtn.addEventListener("click", async function () {
        DS.setLoading(reloadBtn, true, "加载中");
        try {
          const data = await DS.get("/api/reload");
          DS.toast(
            "数据已重新加载：" + (data.stockCount || 0) + " 支股票",
            "success"
          );
          await refreshStatus();
        } catch (err) {
          DS.toast("重新加载失败：" + err.message, "error");
        } finally {
          DS.setLoading(reloadBtn, false);
        }
      });
    }
  }

  async function refreshStatus() {
    const target = document.getElementById("data-status");
    if (!target) return;
    try {
      const data = await DS.get("/api/overview");
      if (!data.ok) {
        target.textContent = "数据未就绪";
        return;
      }
      target.textContent =
        (data.stockCount || 0) +
        " 支股票 · " +
        DS.formatNum(data.detailRowCount, 0) +
        " 条行情";
      const range = document.getElementById("data-range");
      if (range) {
        const dates = data.dateRange || {};
        range.textContent =
          "行情区间 " + (dates.min || "—") + " – " + (dates.max || "—");
      }
      if (DS.onOverview) {
        DS.onOverview(data);
      } else {
        document.dispatchEvent(
          new CustomEvent("ds:overview", { detail: data })
        );
      }
    } catch (err) {
      target.textContent = "服务未连接";
    }
  }

  DS.toast = function (message, type) {
    let stack = document.querySelector(".toast-stack");
    if (!stack) {
      stack = document.createElement("div");
      stack.className = "toast-stack";
      document.body.appendChild(stack);
    }
    const toast = document.createElement("div");
    toast.className = "toast " + (type || "info");
    toast.textContent = message;
    stack.appendChild(toast);
    setTimeout(function () {
      toast.classList.add("hide");
      setTimeout(function () {
        toast.remove();
      }, 220);
    }, 3600);
  };

  document.addEventListener("DOMContentLoaded", function () {
    const pageId = document.body.dataset.page || "home";
    renderSidebar(pageId);
    renderTopbar(pageId);
    refreshStatus();

    if (window.location.protocol === "file:") {
      DS.toast("请通过本地服务器访问：http://127.0.0.1:8080", "warn");
    }
  });
})();
