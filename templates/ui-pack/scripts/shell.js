(() => {
  'use strict';
  const $ = (id) => document.getElementById(id);
  const state = { tabs: [], activeTabId: null, privateMode: false };
  const api = window.arbor;
  async function request(type, payload = {}) {
    if (!api || typeof api.request !== 'function') throw new Error('Arbor UI API is unavailable');
    return api.request(type, payload);
  }
  function normalizeAddress(value) {
    const v = value.trim();
    if (!v) return '';
    if (/^(https?|about|file):/i.test(v)) return v;
    if (/^[\w.-]+\.[a-z]{2,}([/:?#]|$)/i.test(v)) return `https://${v}`;
    return `https://www.google.com/search?q=${encodeURIComponent(v)}`;
  }
  function renderTabs() {
    $('tabs').replaceChildren();
    for (const tab of state.tabs) {
      const b = document.createElement('button'); b.className = 'tab'; b.role = 'tab';
      b.setAttribute('aria-selected', String(tab.active)); b.textContent = tab.title || tab.url || 'New Tab';
      b.title = tab.url || '';
      b.addEventListener('click', () => request('tabs.activate', { tabId: tab.id }).catch(showError));
      $('tabs').append(b);
    }
  }
  async function refresh() {
    const result = await request('tabs.list');
    state.tabs = result || [];
    const active = state.tabs.find(t => t.active);
    state.activeTabId = active?.id ?? null;
    $('address').value = active?.url || '';
    renderTabs();
  }
  function showError(error) { $('status-text').textContent = error?.message || String(error); }
  $('navigate').addEventListener('submit', async e => {
    e.preventDefault(); const url = normalizeAddress($('address').value); if (!url || state.activeTabId == null) return;
    try { await request('navigation.go', { tabId: state.activeTabId, url }); } catch (error) { showError(error); }
  });
  $('new-tab').addEventListener('click', async () => {
    try { await request('tabs.create', { windowId: await api.currentWindowId(), url: 'about:blank' }); await refresh(); } catch (error) { showError(error); }
  });
  $('reload').addEventListener('click', () => state.activeTabId != null && request('navigation.reload', { tabId: state.activeTabId }).catch(showError));
  $('back').addEventListener('click', () => state.activeTabId != null && request('navigation.back', { tabId: state.activeTabId }).catch(showError));
  $('forward').addEventListener('click', () => state.activeTabId != null && request('navigation.forward', { tabId: state.activeTabId }).catch(showError));
  $('menu').addEventListener('click', () => request('app.menu', {}).catch(showError));
  if (api?.on) api.on('tabs.changed', refresh);
  if (api?.on) api.on('navigation.changed', refresh);
  if (api?.getWindowMode) api.getWindowMode().then(mode => { state.privateMode = mode === 'private'; $('mode').textContent = state.privateMode ? 'Private browsing' : 'Normal browsing'; }).catch(showError);
  refresh().catch(showError);
})();
