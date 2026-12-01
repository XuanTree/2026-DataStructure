(function () {
  const DS = window.DS || {};

  const graph = {
    nodes: [],
    links: [],
    nodeMap: new Map(),
  };
  const view = {
    scale: 1,
    panX: 0,
    panY: 0,
    selected: null,
    hover: null,
    dragging: false,
    moved: false,
    startX: 0,
    startY: 0,
    startPanX: 0,
    startPanY: 0,
  };
  const state = {
    stats: null,
    typeFilter: "all",
    edgeLimit: 600,
    graphLoaded: false,
    visibleNodes: [],
    visibleLinks: [],
    activeTab: "entity",
  };

  function setText(id, value) {
    const el = document.getElementById(id);
    if (el) el.textContent = value;
  }

  function setBadge(id, text, cls) {
    const el = document.getElementById(id);
    if (!el) return;
    el.textContent = text;
    el.className = "badge " + (cls || "badge-slate");
  }

  // ---------------- 标签页 ----------------
  function activateTab(tab) {
    state.activeTab = tab;
    document.querySelectorAll("#kg-tabs .tab-btn").forEach(function (btn) {
      btn.classList.toggle("active", btn.dataset.tab === tab);
    });
    document.querySelectorAll(".tab-panel").forEach(function (panel) {
      panel.classList.toggle("active", panel.dataset.panel === tab);
    });
    if (tab === "graph") {
      requestAnimationFrame(function () {
        if (!state.graphLoaded) {
          loadGraph();
        } else {
          resizeCanvas();
          drawGraph();
        }
      });
    }
  }

  // ---------------- 第17关：实体识别 ----------------
  function renderEntityResult(data) {
    const host = document.getElementById("entity-result");
    const note = document.getElementById("entity-result-note");
    if (!host) return;
    const entities = data.entities || [];
    if (!entities.length) {
      host.innerHTML =
        '<div class="alert alert-warn"><span>无匹配</span><div>' +
        DS.escapeHtml(data.message || "没有识别到实体") +
        "</div></div>";
      setBadge("entity-result-badge", "无匹配", "badge-amber");
      if (note) note.textContent = "规则未匹配到任何实体。";
      return;
    }
    host.innerHTML =
      '<div class="alert alert-success"><span>识别成功</span><div>共识别 ' +
      DS.formatNum(entities.length, 0) +
      " 个实体。</div></div>" +
      '<div class="chip-list" style="margin-top:12px">' +
      entities
        .map(function (entity, index) {
          return (
            '<span class="chip"><b>#' +
            (index + 1) +
            "</b> " +
            DS.escapeHtml(entity) +
            "</span>"
          );
        })
        .join("") +
      "</div>";
    setBadge("entity-result-badge", "识别成功", "badge-teal");
    if (note) {
      note.textContent =
        "规则 " + (data.rule || "") + " 共识别 " + entities.length + " 个实体。";
    }
  }

  async function runEntity(event) {
    if (event) event.preventDefault();
    const rule = document.getElementById("entity-rule");
    const text = document.getElementById("entity-text");
    const button = document.querySelector("#entity-form button[type=submit]");
    if (!rule || !text) return;
    DS.setLoading(button, true, "识别中");
    try {
      const data = await DS.post("/api/kg/recognize", {
        rule: rule.value,
        text: text.value,
      });
      renderEntityResult(data);
    } catch (err) {
      DS.toast("实体识别失败：" + err.message, "error");
      const host = document.getElementById("entity-result");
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

  // ---------------- 第18关：关系抽取 ----------------
  function renderRelationResult(data) {
    const host = document.getElementById("relation-result");
    const note = document.getElementById("relation-result-note");
    if (!host) return;
    const hits = data.hits || [];
    if (!hits.length) {
      host.innerHTML =
        '<div class="alert alert-warn"><span>无关系</span><div>' +
        DS.escapeHtml(data.message || "实体之间不存在关系") +
        "</div></div>";
      setBadge("relation-result-badge", "无关系", "badge-amber");
      if (note) note.textContent = "两个实体之间没有匹配到规则。";
      return;
    }
    host.innerHTML =
      '<div class="alert alert-success"><span>抽取成功</span><div>共匹配 ' +
      DS.formatNum(hits.length, 0) +
      " 条关系三元组。</div></div>" +
      '<div class="chip-list" style="margin-top:12px;flex-direction:column;align-items:stretch">' +
      hits
        .map(function (hit, index) {
          return (
            '<div class="kg-edge" style="padding:11px 12px">' +
            '<span class="badge badge-slate">#' +
            (index + 1) +
            "</span>" +
            '<span class="target">' +
            DS.escapeHtml(hit.head) +
            "</span>" +
            '<span class="rel badge badge-teal">' +
            DS.escapeHtml(hit.relation) +
            "</span>" +
            '<span class="target">' +
            DS.escapeHtml(hit.tail) +
            "</span></div>"
          );
        })
        .join("") +
      "</div>";
    setBadge("relation-result-badge", "抽取成功", "badge-violet");
    if (note) note.textContent = "共匹配 " + hits.length + " 条关系规则。";
  }

  async function runRelation(event) {
    if (event) event.preventDefault();
    const e1 = document.getElementById("relation-e1");
    const e2 = document.getElementById("relation-e2");
    const text = document.getElementById("relation-text");
    const button = document.querySelector("#relation-form button[type=submit]");
    if (!e1 || !e2 || !text) return;
    DS.setLoading(button, true, "抽取中");
    try {
      const data = await DS.post("/api/kg/relations", {
        entity1: e1.value,
        entity2: e2.value,
        text: text.value,
      });
      renderRelationResult(data);
    } catch (err) {
      DS.toast("关系抽取失败：" + err.message, "error");
      const host = document.getElementById("relation-result");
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

  // ---------------- 第19关：图谱 ----------------
  function renderTypeList() {
    const host = document.getElementById("kg-type-list");
    if (!host || !state.stats) return;
    const items = (state.stats.entityTypes || []).filter(function (item) {
      return item.count > 0;
    });
    if (!items.length) {
      DS.showEmpty(host, "∅", "暂无实体类型数据");
      return;
    }
    const max = Math.max.apply(
      null,
      items.map(function (item) {
        return item.count;
      })
    );
    host.innerHTML = items
      .map(function (item) {
        const width = max > 0 ? Math.max(2, (item.count / max) * 100) : 0;
        return (
          '<div class="kg-type-row">' +
          "<span>" +
          DS.escapeHtml(item.name) +
          "</span>" +
          '<div class="kg-type-track"><div class="kg-type-fill" style="width:' +
          width.toFixed(1) +
          '%"></div></div>' +
          "<span style=\"text-align:right\">" +
          DS.formatNum(item.count, 0) +
          "</span></div>"
        );
      })
      .join("");
  }

  function renderLegend() {
    const host = document.getElementById("kg-legend");
    if (!host || !state.stats) return;
    const items = state.stats.entityTypes || [];
    host.innerHTML =
      '<span class="legend-item' +
      (state.typeFilter === "all" ? " active" : "") +
      '" data-type="all"><span class="legend-dot" style="background:#94a3b8"></span>全部类型</span>' +
      items
        .map(function (item, index) {
          return (
            '<span class="legend-item' +
            (state.typeFilter === String(index) ? " active" : "") +
            '" data-type="' +
            index +
            '"><span class="legend-dot" style="background:' +
            DS.entityColor(index) +
            '"></span>' +
            DS.escapeHtml(item.name) +
            "</span>"
          );
        })
        .join("");

    host.querySelectorAll(".legend-item").forEach(function (item) {
      item.addEventListener("click", function () {
        const type = item.dataset.type;
        const select = document.getElementById("kg-type-filter");
        if (select) select.value = type;
        setTypeFilter(type);
      });
    });
  }

  function fillTypeFilter() {
    const select = document.getElementById("kg-type-filter");
    if (!select || !state.stats) return;
    const current = state.typeFilter;
    select.innerHTML =
      '<option value="all">全部类型</option>' +
      (state.stats.entityTypes || [])
        .map(function (item, index) {
          return (
            '<option value="' +
            index +
            '">' +
            DS.escapeHtml(item.name) +
            "（" +
            item.count +
            "）</option>"
          );
        })
        .join("");
    select.value = current;
  }

  async function loadStats() {
    try {
      const data = await DS.get("/api/kg/stats");
      state.stats = data;
      setText("kg-stat-nodes", DS.formatNum(data.nodeCount, 0));
      setText("kg-stat-edges", DS.formatNum(data.edgeCount, 0));
      setText("kg-stat-triples", DS.formatNum(data.tripleCount, 0));
      setText("kg-stat-entities", DS.formatNum(data.entityCount, 0));
      renderTypeList();
      renderLegend();
      fillTypeFilter();
    } catch (err) {
      DS.toast("图谱统计加载失败：" + err.message, "error");
    }
  }

  async function loadGraph() {
    const stage = document.querySelector(".kg-stage");
    if (stage) {
      stage.style.opacity = "0.55";
    }
    try {
      const data = await DS.get("/api/kg/graph", { limit: state.edgeLimit });
      graph.nodes = (data.nodes || []).map(function (node) {
        return Object.assign({}, node, {
          x: 0,
          y: 0,
          vx: 0,
          vy: 0,
          placed: false,
        });
      });
      graph.nodeMap = new Map();
      graph.nodes.forEach(function (node) {
        graph.nodeMap.set(node.id, node);
      });
      graph.links = (data.links || [])
        .map(function (link) {
          return Object.assign({}, link, {
            s: graph.nodeMap.get(link.source),
            t: graph.nodeMap.get(link.target),
          });
        })
        .filter(function (link) {
          return link.s && link.t;
        });
      view.selected = null;
      view.hover = null;
      const info = document.getElementById("kg-node-info");
      if (info) {
        info.innerHTML =
          '<div class="empty-state" style="padding:20px"><div class="empty-icon">◇</div><div>未选择节点。</div></div>';
      }
      state.graphLoaded = true;
      if (state.typeFilter !== "all") {
        const type = Number(state.typeFilter);
        const exists = graph.nodes.some(function (node) {
          return node.type === type;
        });
        if (!exists) state.typeFilter = "all";
      }
      applyFilter(true);
      DS.toast(
        "图谱已加载：节点 " +
          graph.nodes.length +
          "，弧 " +
          graph.links.length,
        "info"
      );
    } catch (err) {
      DS.toast("图谱加载失败：" + err.message, "error");
    } finally {
      if (stage) stage.style.opacity = "";
    }
  }

  function computeVisible() {
    if (state.typeFilter === "all") {
      state.visibleNodes = graph.nodes.slice();
    } else {
      const type = Number(state.typeFilter);
      const ids = new Set();
      graph.nodes.forEach(function (node) {
        if (node.type === type) ids.add(node.id);
      });
      graph.links.forEach(function (link) {
        if (ids.has(link.source)) ids.add(link.target);
        if (ids.has(link.target)) ids.add(link.source);
      });
      state.visibleNodes = graph.nodes.filter(function (node) {
        return ids.has(node.id);
      });
    }
    const visibleIds = new Set(
      state.visibleNodes.map(function (node) {
        return node.id;
      })
    );
    state.visibleLinks = graph.links.filter(function (link) {
      return visibleIds.has(link.source) && visibleIds.has(link.target);
    });
  }

  function ensurePositions(nodes, reset) {
    const canvas = document.getElementById("kg-canvas");
    if (!canvas) return;
    const w = canvas.clientWidth || 900;
    const h = canvas.clientHeight || 520;
    const radius = Math.min(w, h) * 0.34;
    nodes.forEach(function (node) {
      if (node.placed && !reset) return;
      let angle, cx, cy;
      if (node.type !== undefined && node.type >= 0) {
        angle = (Math.PI * 2 * node.type) / 10 - Math.PI / 2;
        cx = Math.cos(angle) * radius;
        cy = Math.sin(angle) * radius;
      } else {
        cx = 0;
        cy = 0;
      }
      const spread = node.type === 0 ? 90 : 70;
      node.x = cx + (Math.random() - 0.5) * spread;
      node.y = cy + (Math.random() - 0.5) * spread;
      node.vx = 0;
      node.vy = 0;
      node.placed = true;
    });
  }

  function simulate(nodes, links, iterations) {
    const count = nodes.length;
    if (!count) return;
    const repulsion = count > 420 ? 520 : 900;
    for (let iter = 0; iter < iterations; ++iter) {
      for (let i = 0; i < count; ++i) {
        const a = nodes[i];
        for (let j = i + 1; j < count; ++j) {
          const b = nodes[j];
          let dx = a.x - b.x;
          let dy = a.y - b.y;
          let d2 = dx * dx + dy * dy;
          if (d2 < 1) d2 = 1;
          if (d2 > 120000) continue;
          const d = Math.sqrt(d2);
          const force = Math.min(34, repulsion / d2);
          const fx = (dx / d) * force;
          const fy = (dy / d) * force;
          a.vx += fx;
          a.vy += fy;
          b.vx -= fx;
          b.vy -= fy;
        }
      }
      links.forEach(function (link) {
        const a = link.s;
        const b = link.t;
        let dx = b.x - a.x;
        let dy = b.y - a.y;
        const d = Math.sqrt(dx * dx + dy * dy) || 1;
        const force = (d - 82) * 0.012;
        const fx = (dx / d) * force;
        const fy = (dy / d) * force;
        a.vx += fx;
        a.vy += fy;
        b.vx -= fx;
        b.vy -= fy;
      });
      for (let i = 0; i < count; ++i) {
        const node = nodes[i];
        node.vx += -node.x * 0.0022;
        node.vy += -node.y * 0.0022;
        node.vx *= 0.82;
        node.vy *= 0.82;
        node.x += node.vx;
        node.y += node.vy;
        if (!Number.isFinite(node.x)) node.x = 0;
        if (!Number.isFinite(node.y)) node.y = 0;
      }
    }
  }

  function applyFilter(resetPositions) {
    computeVisible();
    if (!state.visibleNodes.length) {
      const ctx = getContext();
      if (ctx) {
        ctx.setTransform(1, 0, 0, 1, 0, 0);
        ctx.clearRect(0, 0, ctx.canvas.width, ctx.canvas.height);
      }
      renderLegend();
      return;
    }
    ensurePositions(state.visibleNodes, !!resetPositions);
    const iterations =
      state.visibleNodes.length > 900
        ? 24
        : state.visibleNodes.length > 420
          ? 50
          : 100;
    simulate(state.visibleNodes, state.visibleLinks, iterations);
    renderLegend();
    drawGraph();
  }

  function setTypeFilter(type) {
    state.typeFilter = type;
    view.selected = null;
    renderLegend();
    if (state.graphLoaded) {
      applyFilter(false);
      const info = document.getElementById("kg-node-info");
      if (info) {
        info.innerHTML =
          '<div class="empty-state" style="padding:20px"><div class="empty-icon">◇</div><div>未选择节点。</div></div>';
      }
    }
  }

  function getContext() {
    const canvas = document.getElementById("kg-canvas");
    if (!canvas) return null;
    return canvas.getContext("2d");
  }

  function resizeCanvas() {
    const canvas = document.getElementById("kg-canvas");
    if (!canvas) return;
    const dpr = window.devicePixelRatio || 1;
    const width = Math.max(1, Math.floor(canvas.clientWidth * dpr));
    const height = Math.max(1, Math.floor(canvas.clientHeight * dpr));
    if (canvas.width !== width || canvas.height !== height) {
      canvas.width = width;
      canvas.height = height;
    }
  }

  function drawGraph() {
    const canvas = document.getElementById("kg-canvas");
    const ctx = getContext();
    if (!canvas || !ctx) return;
    resizeCanvas();
    const dpr = window.devicePixelRatio || 1;
    const screenW = canvas.width / dpr;
    const screenH = canvas.height / dpr;

    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.save();
    ctx.translate(
      canvas.width / 2 + view.panX * dpr,
      canvas.height / 2 + view.panY * dpr
    );
    ctx.scale(view.scale * dpr, view.scale * dpr);

    state.visibleLinks.forEach(function (link) {
      const selectedRelated =
        view.selected &&
        (link.source === view.selected.id || link.target === view.selected.id);
      ctx.strokeStyle = DS.relationColor(link.relationName);
      ctx.globalAlpha = selectedRelated ? 0.85 : 0.16;
      ctx.lineWidth = (selectedRelated ? 1.8 : 0.8) / view.scale;
      ctx.beginPath();
      ctx.moveTo(link.s.x, link.s.y);
      ctx.lineTo(link.t.x, link.t.y);
      ctx.stroke();
    });
    ctx.globalAlpha = 1;

    const labels = state.visibleNodes
      .slice()
      .sort(function (a, b) {
        return (b.degree || 0) - (a.degree || 0);
      });
    const labelIds = new Set(
      labels.slice(0, 46).map(function (node) {
        return node.id;
      })
    );
    if (view.selected) labelIds.add(view.selected.id);
    if (view.hover) labelIds.add(view.hover.id);

    state.visibleNodes.forEach(function (node) {
      const radius = 3 + Math.sqrt(Math.max(1, node.degree || 1)) * 0.72;
      ctx.beginPath();
      ctx.arc(node.x, node.y, radius, 0, Math.PI * 2);
      ctx.fillStyle = DS.entityColor(node.type);
      ctx.globalAlpha = 0.92;
      ctx.fill();
      ctx.globalAlpha = 1;
      ctx.lineWidth = 0.8 / view.scale;
      ctx.strokeStyle = "rgba(3, 10, 20, 0.75)";
      ctx.stroke();

      if (view.selected === node) {
        ctx.beginPath();
        ctx.arc(node.x, node.y, radius + 4 / view.scale, 0, Math.PI * 2);
        ctx.strokeStyle = "#ffffff";
        ctx.lineWidth = 2 / view.scale;
        ctx.stroke();
      } else if (view.hover === node) {
        ctx.beginPath();
        ctx.arc(node.x, node.y, radius + 3 / view.scale, 0, Math.PI * 2);
        ctx.strokeStyle = "rgba(255,255,255,0.55)";
        ctx.lineWidth = 1.4 / view.scale;
        ctx.stroke();
      }

      if (labelIds.has(node.id) && view.scale > 0.45) {
        ctx.font = (10.5 / view.scale) + "px 'PingFang SC', 'Microsoft YaHei', sans-serif";
        ctx.textAlign = "center";
        ctx.textBaseline = "top";
        ctx.fillStyle = "rgba(230, 237, 247, 0.78)";
        const text =
          node.name.length > 12 ? node.name.slice(0, 11) + "…" : node.name;
        ctx.fillText(text, node.x, node.y + radius + 3 / view.scale);
      }
    });
    ctx.restore();

    if (!state.visibleNodes.length) {
      ctx.fillStyle = "rgba(143, 163, 189, 0.75)";
      ctx.font = "13px 'PingFang SC', 'Microsoft YaHei', sans-serif";
      ctx.textAlign = "center";
      ctx.fillText(
        "该过滤条件下没有可展示的节点",
        screenW / 2,
        screenH / 2
      );
    }
  }

  function hitTest(clientX, clientY) {
    const canvas = document.getElementById("kg-canvas");
    if (!canvas) return null;
    const rect = canvas.getBoundingClientRect();
    const x = clientX - rect.left;
    const y = clientY - rect.top;
    const worldX = (x - rect.width / 2 - view.panX) / view.scale;
    const worldY = (y - rect.height / 2 - view.panY) / view.scale;
    let best = null;
    let bestDist = Infinity;
    const threshold = 15 / view.scale;
    state.visibleNodes.forEach(function (node) {
      const dx = node.x - worldX;
      const dy = node.y - worldY;
      const dist = Math.sqrt(dx * dx + dy * dy);
      const radius = 3 + Math.sqrt(Math.max(1, node.degree || 1)) * 0.72;
      if (dist <= radius + threshold && dist < bestDist) {
        best = node;
        bestDist = dist;
      }
    });
    return best;
  }

  function showNodeInfo(node) {
    const host = document.getElementById("kg-node-info");
    if (!host) return;
    if (!node) {
      host.innerHTML =
        '<div class="empty-state" style="padding:20px"><div class="empty-icon">◇</div><div>未选择节点。</div></div>';
      return;
    }
    const typeName =
      node.typeName ||
      (state.stats && state.stats.entityTypes[node.type]
        ? state.stats.entityTypes[node.type].name
        : "未知");
    const edges = graph.links.filter(function (link) {
      return link.source === node.id || link.target === node.id;
    });
    const edgeHtml = edges
      .slice(0, 30)
      .map(function (link) {
        const otherId = link.source === node.id ? link.target : link.source;
        const other = graph.nodeMap.get(otherId);
        return (
          '<div class="kg-edge"><span class="rel">' +
          DS.escapeHtml(link.relationName) +
          '</span><span class="target">' +
          DS.escapeHtml(other ? other.name : otherId) +
          "</span></div>"
        );
      })
      .join("");
    host.innerHTML =
      "<h4>" +
      DS.escapeHtml(node.name) +
      "</h4>" +
      '<div class="chip-list"><span class="badge ' +
      DS.badgeClass(typeName) +
      '">' +
      DS.escapeHtml(typeName) +
      '</span><span class="badge badge-slate">度 ' +
      DS.formatNum(node.degree, 0) +
      "</span></div>" +
      '<div class="kg-edge-list">' +
      (edgeHtml ||
        '<div class="muted" style="font-size:11.5px">该节点在当前视图内没有边。</div>') +
      "</div>";
  }

  function bindCanvas() {
    const canvas = document.getElementById("kg-canvas");
    if (!canvas) return;

    canvas.addEventListener("mousedown", function (event) {
      view.dragging = true;
      view.moved = false;
      view.startX = event.clientX;
      view.startY = event.clientY;
      view.startPanX = view.panX;
      view.startPanY = view.panY;
      canvas.classList.add("dragging");
    });

    window.addEventListener("mousemove", function (event) {
      if (!view.dragging) return;
      const dx = event.clientX - view.startX;
      const dy = event.clientY - view.startY;
      if (Math.abs(dx) + Math.abs(dy) > 3) view.moved = true;
      view.panX = view.startPanX + dx;
      view.panY = view.startPanY + dy;
      drawGraph();
    });

    window.addEventListener("mouseup", function (event) {
      if (!view.dragging) return;
      view.dragging = false;
      canvas.classList.remove("dragging");
      if (!view.moved) {
        const node = hitTest(event.clientX, event.clientY);
        view.selected = node;
        showNodeInfo(node);
        drawGraph();
      }
    });

    canvas.addEventListener("mousemove", function (event) {
      if (view.dragging) return;
      const node = hitTest(event.clientX, event.clientY);
      if (node !== view.hover) {
        view.hover = node;
        drawGraph();
      }
      canvas.style.cursor = node ? "pointer" : "grab";
    });

    canvas.addEventListener("mouseleave", function () {
      view.hover = null;
      drawGraph();
    });

    canvas.addEventListener(
      "wheel",
      function (event) {
        event.preventDefault();
        const rect = canvas.getBoundingClientRect();
        const mx = event.clientX - rect.left;
        const my = event.clientY - rect.top;
        const oldScale = view.scale;
        const next = Math.min(
          3,
          Math.max(0.3, oldScale * Math.exp(-event.deltaY * 0.0012))
        );
        const cx = mx - rect.width / 2;
        const cy = my - rect.height / 2;
        const worldX = (cx - view.panX) / oldScale;
        const worldY = (cy - view.panY) / oldScale;
        view.scale = next;
        view.panX = cx - worldX * next;
        view.panY = cy - worldY * next;
        drawGraph();
      },
      { passive: false }
    );

    window.addEventListener("resize", function () {
      drawGraph();
    });
  }

  function bindGraphControls() {
    const typeFilter = document.getElementById("kg-type-filter");
    if (typeFilter) {
      typeFilter.addEventListener("change", function () {
        setTypeFilter(typeFilter.value);
      });
    }
    const edgeLimit = document.getElementById("kg-edge-limit");
    if (edgeLimit) {
      edgeLimit.addEventListener("change", function () {
        state.edgeLimit = Number(edgeLimit.value) || 600;
        state.graphLoaded = false;
        loadGraph();
      });
    }
    const reload = document.getElementById("kg-reload");
    if (reload) {
      reload.addEventListener("click", async function () {
        DS.setLoading(reload, true, "加载中");
        state.graphLoaded = false;
        await loadStats();
        await loadGraph();
        DS.setLoading(reload, false);
      });
    }
  }

  function bindExamples() {
    document.querySelectorAll("[data-entity-rule]").forEach(function (chip) {
      chip.addEventListener("click", function () {
        const rule = document.getElementById("entity-rule");
        const text = document.getElementById("entity-text");
        if (rule) rule.value = chip.dataset.entityRule || "";
        if (text) text.value = chip.dataset.entityText || "";
        runEntity();
      });
    });
    const relationExamples = {
      "主营业务为": {
        e1: "同惠电子",
        e2: "电子测量仪器的研发、生产与销售",
        text: "同惠电子专注于电子测量仪器的研发、生产与销售。",
      },
      "所属机构": {
        e1: "乐鑫科技",
        e2: "乐鑫信息科技(上海)股份有限公司",
        text: "乐鑫科技所属机构为乐鑫信息科技(上海)股份有限公司。",
      },
      "具有注册地址": {
        e1: "乐鑫科技",
        e2: "中国（上海）自由贸易试验区碧波路690号2号楼204室",
        text: "乐鑫科技位于中国（上海）自由贸易试验区碧波路690号2号楼204室。",
      },
    };
    document.querySelectorAll("[data-rel]").forEach(function (chip) {
      chip.addEventListener("click", function () {
        const sample = relationExamples[chip.dataset.rel];
        if (!sample) return;
        const e1 = document.getElementById("relation-e1");
        const e2 = document.getElementById("relation-e2");
        const text = document.getElementById("relation-text");
        if (e1) e1.value = sample.e1;
        if (e2) e2.value = sample.e2;
        if (text) text.value = sample.text;
        runRelation();
      });
    });
  }

  document.addEventListener("DOMContentLoaded", function () {
    document.querySelectorAll("#kg-tabs .tab-btn").forEach(function (btn) {
      btn.addEventListener("click", function () {
        activateTab(btn.dataset.tab);
      });
    });
    const entityForm = document.getElementById("entity-form");
    if (entityForm) {
      entityForm.addEventListener("submit", runEntity);
    }
    const relationForm = document.getElementById("relation-form");
    if (relationForm) {
      relationForm.addEventListener("submit", runRelation);
    }
    bindCanvas();
    bindGraphControls();
    bindExamples();
    loadStats();
    if (window.location.hash === "#graph") {
      activateTab("graph");
    }
  });
})();
