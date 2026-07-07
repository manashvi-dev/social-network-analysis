// ── State ──────────────────────────────────────────────────────────────────
let nodes = [], edges = [], animFrame = null;
let dragging = null, dragOffX = 0, dragOffY = 0;
const NODE_R = 22;
const COLORS = ['#e94560','#3b82f6','#4caf50','#f59e0b','#8b5cf6','#ec4899','#06b6d4'];

// ── Canvas setup ───────────────────────────────────────────────────────────
const canvas = document.getElementById('network-canvas');
const ctx    = canvas.getContext('2d');

function resizeCanvas() {
    const area = document.getElementById('canvas-area');
    canvas.width  = area.clientWidth;
    canvas.height = area.clientHeight;
}
window.addEventListener('resize', () => { resizeCanvas(); drawGraph(); });
resizeCanvas();

// ── Force-directed layout ──────────────────────────────────────────────────
function initPositions() {
    const cx = canvas.width / 2, cy = canvas.height / 2;
    const r  = Math.min(cx, cy) * 0.6;
    nodes.forEach((n, i) => {
        const angle = (2 * Math.PI * i) / nodes.length;
        n.x = cx + r * Math.cos(angle);
        n.y = cy + r * Math.sin(angle);
        n.vx = 0; n.vy = 0;
    });
}

function simulate() {
    const k = 80, rep = 5000, damp = 0.85;
    nodes.forEach(a => {
        let fx = 0, fy = 0;

        // repulsion
        nodes.forEach(b => {
            if (a === b) return;
            const dx = a.x - b.x, dy = a.y - b.y;
            const d  = Math.sqrt(dx*dx + dy*dy) || 1;
            fx += rep / (d*d) * (dx/d);
            fy += rep / (d*d) * (dy/d);
        });

        // attraction along edges
        edges.forEach(e => {
            let other = null;
            if (e.source === a.id) other = nodes.find(n => n.id === e.target);
            if (e.target === a.id) other = nodes.find(n => n.id === e.source);
            if (!other) return;
            const dx = other.x - a.x, dy = other.y - a.y;
            const d  = Math.sqrt(dx*dx + dy*dy) || 1;
            fx += (d - k) * (dx/d) * 0.3;
            fy += (d - k) * (dy/d) * 0.3;
        });

        // center gravity
        fx += (canvas.width/2  - a.x) * 0.01;
        fy += (canvas.height/2 - a.y) * 0.01;

        a.vx = (a.vx + fx) * damp;
        a.vy = (a.vy + fy) * damp;

        if (a !== dragging) {
            a.x = Math.max(NODE_R, Math.min(canvas.width  - NODE_R, a.x + a.vx));
            a.y = Math.max(NODE_R, Math.min(canvas.height - NODE_R, a.y + a.vy));
        }
    });
}

function drawGraph() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);

    // edges
    edges.forEach(e => {
        const src = nodes.find(n => n.id === e.source);
        const dst = nodes.find(n => n.id === e.target);
        if (!src || !dst) return;

        ctx.beginPath();
        ctx.moveTo(src.x, src.y);
        ctx.lineTo(dst.x, dst.y);
        ctx.strokeStyle = 'rgba(255,255,255,0.15)';
        ctx.lineWidth   = Math.max(1, e.weight / 3);
        ctx.stroke();

        // weight label
        const mx = (src.x + dst.x) / 2, my = (src.y + dst.y) / 2;
        ctx.fillStyle = 'rgba(255,255,255,0.4)';
        ctx.font = '11px Segoe UI';
        ctx.textAlign = 'center';
        ctx.fillText(e.weight, mx, my);
    });

    // nodes
    nodes.forEach((n, i) => {
        const color = COLORS[i % COLORS.length];

        // glow
        const grad = ctx.createRadialGradient(n.x, n.y, 0, n.x, n.y, NODE_R * 1.8);
        grad.addColorStop(0, color + '40');
        grad.addColorStop(1, 'transparent');
        ctx.beginPath();
        ctx.arc(n.x, n.y, NODE_R * 1.8, 0, Math.PI * 2);
        ctx.fillStyle = grad;
        ctx.fill();

        // circle
        ctx.beginPath();
        ctx.arc(n.x, n.y, NODE_R, 0, Math.PI * 2);
        ctx.fillStyle = color;
        ctx.fill();

        // highlight ring
        if (n.highlighted) {
            ctx.beginPath();
            ctx.arc(n.x, n.y, NODE_R + 4, 0, Math.PI * 2);
            ctx.strokeStyle = '#fff';
            ctx.lineWidth = 2;
            ctx.stroke();
        }

        // label
        ctx.fillStyle = '#fff';
        ctx.font = 'bold 12px Segoe UI';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        ctx.fillText(n.id.length > 6 ? n.id.slice(0,6) : n.id, n.x, n.y);
    });
}

let tick = 0;
function loop() {
    if (tick++ < 300) simulate();
    drawGraph();
    animFrame = requestAnimationFrame(loop);
}

// ── Drag ──────────────────────────────────────────────────────────────────
canvas.addEventListener('mousedown', e => {
    const rect = canvas.getBoundingClientRect();
    const mx = e.clientX - rect.left, my = e.clientY - rect.top;
    dragging = nodes.find(n => Math.hypot(n.x-mx, n.y-my) < NODE_R) || null;
    if (dragging) { dragOffX = dragging.x - mx; dragOffY = dragging.y - my; }
});
canvas.addEventListener('mousemove', e => {
    if (!dragging) return;
    const rect = canvas.getBoundingClientRect();
    dragging.x = e.clientX - rect.left + dragOffX;
    dragging.y = e.clientY - rect.top  + dragOffY;
});
canvas.addEventListener('mouseup',   () => { dragging = null; });
canvas.addEventListener('mouseleave',() => { dragging = null; });

// ── API calls ──────────────────────────────────────────────────────────────
async function loadGraph() {
    try {
        const [gRes, sRes] = await Promise.all([
            fetch('/api/graph'),
            fetch('/api/stats'),
        ]);
        const gData = await gRes.json();
        const sData = await sRes.json();

        nodes = gData.nodes.map(n => ({ id: n.id, x: 0, y: 0, vx: 0, vy: 0, highlighted: false }));
        edges = gData.edges;
        tick  = 0;
        initPositions();

        document.getElementById('stat-nodes').textContent = sData.nodes;
        document.getElementById('stat-edges').textContent = sData.edges;
        document.getElementById('stat-avg').textContent   = sData.avgDegree.toFixed(1);
        document.getElementById('stat-max').textContent   = sData.maxDegree;
    } catch(e) { showToast('Failed to load graph'); }
}

async function addUser() {
    const name = val('add-name'), age = val('add-age'), bio = val('add-bio');
    if (!name) { showToast('Name required'); return; }
    await post('/api/user', {name, age: parseInt(age)||0, bio});
    clear('add-name','add-age','add-bio');
    showToast(`User "${name}" added`);
    await loadGraph();
}

async function addFriend() {
    const u = val('friend-u'), v = val('friend-v'), w = parseInt(val('friend-w'))||5;
    if (!u || !v) { showToast('Both users required'); return; }
    await post('/api/friend', {u, v, weight: w});
    clear('friend-u','friend-v');
    showToast(`Friendship added: ${u} ↔ ${v}`);
    await loadGraph();
}

async function removeFriend() {
    const u = val('remove-u'), v = val('remove-v');
    if (!u || !v) { showToast('Both users required'); return; }
    await del('/api/friend', {u, v});
    clear('remove-u','remove-v');
    showToast(`Friendship removed: ${u} ↔ ${v}`);
    await loadGraph();
}

async function getSuggestions() {
    const u = val('suggest-u');
    if (!u) { showToast('Username required'); return; }
    const data = await post('/api/suggest', {u});
    highlightNodes(data.suggestions);
    showResults('Friend Suggestions for ' + u,
        data.suggestions.length === 0
            ? '<div class="empty-state">No suggestions found</div>'
            : data.suggestions.map(s =>
                `<div class="result-item"><span class="name">${s}</span>
                 <span class="score">2nd degree</span></div>`
              ).join('')
    );
}

async function getRecommendations() {
    const u = val('recommend-u'), n = parseInt(val('recommend-n'))||5;
    if (!u) { showToast('Username required'); return; }
    const data = await post('/api/recommend', {u, n});
    highlightNodes(data.recommendations.map(r => r.name));
    showResults('Jaccard Recommendations for ' + u,
        data.recommendations.length === 0
            ? '<div class="empty-state">No recommendations found</div>'
            : data.recommendations.map(r =>
                `<div class="result-item">
                   <span class="name">${r.name}</span>
                   <span class="score highlight">${r.score.toFixed(3)}</span>
                 </div>`
              ).join('')
    );
}

async function getMutual() {
    const u = val('mutual-u'), v = val('mutual-v');
    if (!u || !v) { showToast('Both users required'); return; }
    const data = await post('/api/mutual', {u, v});
    highlightNodes(data.mutual);
    showResults(`Mutual Friends: ${u} & ${v}`,
        data.mutual.length === 0
            ? '<div class="empty-state">No mutual friends</div>'
            : data.mutual.map(m =>
                `<div class="result-item"><span class="name">${m}</span></div>`
              ).join('')
    );
}

async function getPageRank() {
    const data = await fetch('/api/pagerank').then(r => r.json());
    showResults('PageRank Influence Scores',
        `<div class="result-list">` +
        data.pagerank.slice(0,8).map((r,i) =>
            `<div class="result-item">
               <span class="name">${i+1}. ${r.name}</span>
               <span class="score highlight">${r.score.toFixed(5)}</span>
             </div>`
        ).join('') +
        `</div>`
    );
}

async function getBetweenness() {
    const data = await fetch('/api/betweenness').then(r => r.json());
    showResults('Betweenness Centrality (Bridge Users)',
        `<div class="result-list">` +
        data.betweenness.slice(0,8).map((r,i) =>
            `<div class="result-item">
               <span class="name">${i+1}. ${r.name}</span>
               <span class="score highlight">${r.score.toFixed(4)}</span>
             </div>`
        ).join('') +
        `</div>`
    );
}

async function getCommunities() {
    const data = await fetch('/api/communities').then(r => r.json());
    showResults('Detected Communities',
        `<div class="community-list">` +
        data.communities.map((c, i) =>
            `<div class="community">
               <div class="community-label">Community ${i+1}</div>
               <div class="community-members">
                 ${c.map(m => `<span class="member-tag">${m}</span>`).join('')}
               </div>
             </div>`
        ).join('') +
        `</div>`
    );
}

async function dijkstra() {
    const src = val('dijk-src'), dst = val('dijk-dst');
    if (!src || !dst) { showToast('Both users required'); return; }
    const data = await post('/api/dijkstra', {src, dst});
    highlightNodes(data.path);
    if (data.cost === -1) {
        showResults('Shortest Path', '<div class="empty-state">No path found</div>');
        return;
    }
    const pathHTML = data.path.map((n,i) =>
        `<span class="path-node">${n}</span>` +
        (i < data.path.length-1 ? '<span class="path-arrow">→</span>' : '')
    ).join('');
    showResults('Dijkstra Shortest Path',
        `<div class="path-display">${pathHTML}</div>
         <div style="margin-top:10px;font-size:13px;color:var(--muted)">
           Total cost: <strong style="color:var(--text)">${data.cost}</strong>
         </div>`
    );
}

async function sixDegrees() {
    const u = val('six-u'), v = val('six-v');
    if (!u || !v) { showToast('Both users required'); return; }
    const data = await post('/api/sixdegrees', {u, v});
    const color = data.holds ? '#4caf50' : '#e94560';
    const icon  = data.holds ? '✓' : '✗';
    showResults('Six Degrees of Separation',
        data.hops === -1
            ? '<div class="empty-state">No connection found</div>'
            : `<div style="text-align:center;padding:12px 0">
                 <div style="font-size:36px;color:${color}">${icon}</div>
                 <div style="font-size:28px;font-weight:700;margin:8px 0">${data.hops}</div>
                 <div style="font-size:13px;color:var(--muted)">degrees of separation</div>
                 <div style="margin-top:8px;font-size:13px;color:${color}">
                   ${data.holds ? 'Six degrees holds!' : 'More than 6 degrees apart'}
                 </div>
               </div>`
    );
}

// ── Helpers ────────────────────────────────────────────────────────────────
function val(id) { return document.getElementById(id).value.trim(); }
function clear(...ids) { ids.forEach(id => document.getElementById(id).value = ''); }

async function post(url, body) {
    const res = await fetch(url, {
        method: 'POST',
        headers: {'Content-Type':'application/json'},
        body: JSON.stringify(body)
    });
    return res.json();
}

async function del(url, body) {
    return fetch(url, {
        method: 'DELETE',
        headers: {'Content-Type':'application/json'},
        body: JSON.stringify(body)
    });
}

function showResults(title, html) {
    document.getElementById('results-title').textContent = title;
    document.getElementById('results-body').innerHTML = html;
}

function highlightNodes(ids) {
    const set = new Set(ids);
    nodes.forEach(n => n.highlighted = set.has(n.id));
}

function showToast(msg) {
    const el = document.getElementById('toast');
    el.textContent = msg;
    el.classList.add('show');
    setTimeout(() => el.classList.remove('show'), 2800);
}

function switchTab(name) {
    document.querySelectorAll('.tab').forEach((t,i) => {
        t.classList.toggle('active', ['network','analyze','path'][i] === name);
    });
    document.querySelectorAll('.tab-content').forEach((c,i) => {
        c.classList.toggle('active', ['network','analyze','path'][i] === name);
    });
}

// ── Boot ───────────────────────────────────────────────────────────────────
loadGraph().then(() => loop());