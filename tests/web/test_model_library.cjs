const test = require("node:test");
const assert = require("node:assert/strict");
const {
  project,
  safeImage,
  supported,
  GeometryTransfer,
  statusLabel,
  accessibleVersions,
} = require("../../resources/web/model_library/library-state.js");
const owned = [
  {id: "published", versionId: "v1", title: "已发布", owned: true, status: "published"},
  {id: "draft", versionId: "v2", title: "待发布", owned: true, status: "draft", visibility: "private"},
  {id: "withdrawn", versionId: "v3", title: "已撤回", owned: true, withdrawn: true},
];
const activity = {id: "other", versionId: "v1", title: "别人的模型"};
const local = {key: "local", title: "本地模型", owned: true, local: true};
test("owned website records use existing tags and only returned versions", () => {
  assert.equal(statusLabel(owned[0]), "已发布");
  assert.equal(statusLabel(owned[1]), "草稿 · 私有");
  assert.equal(statusLabel(owned[2]), "已撤回");
  assert.equal(statusLabel({status: "draft"}), "");
  const value = {owned: true, version: {id: "v"},
    versions: [{id: "v", status: "published"}, {id: "d", status: "draft"}]};
  assert.deepEqual(accessibleVersions(value), value.versions);
  assert.deepEqual(accessibleVersions({...value, owned: false}), [value.versions[0]]);
});

test("my models shows only owned uploads in the supplied catalog order", () => {
  const items = project([owned[1], local, activity, owned[2], owned[0]], new Set(), "mine", "models");
  assert.deepEqual(items.map(item => item.key), ["draft:v2", "withdrawn:v3", "published:v1"]);
});

test("other library scopes display online records without local history", () => {
  const records = [activity, local, owned[0]];
  for (const filter of ["all", "likes", "favorites", "downloads", "views"])
    assert.deepEqual(project(records, new Set(), "mine", filter).map(item => item.id), ["other", "published"]);
  assert.equal(project([local], new Set(), "library", "all").length, 0);
});

test("download status attaches only to the exact website model and version", () => {
  const records = [owned[0], {...owned[0], versionId: "v2"}, activity];
  const items = project(records, new Set(["published:v1", "local-only:v1"]), "mine", "all");
  assert.deepEqual(items.map(item => item.downloaded), [true, false, false]);
  assert.equal(project([], new Set(["published:v1"]), "mine", "all").length, 0);
});

test("only native-provided data images can render and only native formats can be consumed", () => {
  assert.ok(safeImage("data:image/png;base64,YQ=="));
  for (const value of [
    "file:///secret",
    "https://platform.test/image",
    "javascript:alert(1)",
    "data:text/html;base64,YQ==",
  ])
    assert.equal(safeImage(value), false);
  for (const file of [
    "model.glb",
    "model.obj",
    "model.3mf",
    "model.stl",
    "model.step",
    "model.stp",
  ])
    assert.ok(supported(file));
  assert.equal(supported("model.exe"), false);
});

test("geometry delivery rejects stale, missing and oversized chunks", () => {
  const transfer = new GeometryTransfer();
  assert.equal(transfer.begin("m:v", 3, 64 * 1024 * 1024 + 1), false);
  assert.ok(transfer.begin("m:v", 3, 20));
  const bytes = Buffer.alloc(20, 7);
  assert.equal(transfer.append("old:v", 2, 0, bytes.toString("base64")), false);
  assert.ok(
    transfer.append("m:v", 3, 0, bytes.subarray(0, 10).toString("base64")),
  );
  assert.equal(transfer.finish("m:v", 3), null);
  assert.ok(
    transfer.append("m:v", 3, 10, bytes.subarray(10).toString("base64")),
  );
  assert.deepEqual(Buffer.from(transfer.finish("m:v", 3)), bytes);
  transfer.begin("m:v", 4, 20);
  assert.equal(transfer.append("m:v", 4, 1, "AA=="), false);
  assert.equal(transfer.finish("m:v", 4), null);
});


test("model library batches commit one browser frame and preserve invalidation during render", () => {
  const {FrameUpdates} = require("../../resources/web/model_library/library-state.js");
  const queue = [];
  let commits = 0;
  const updates = new FrameUpdates(fn => queue.push(fn), () => {
    ++commits;
    if (commits === 1) updates.request();
  });
  updates.batch(() => {
    for (let i=0; i<20; ++i) updates.request();
    updates.batch(() => updates.request());
    assert.equal(queue.length, 0);
  });
  updates.batch(() => updates.request());
  assert.equal(queue.length, 1);
  queue.shift()();
  assert.equal(commits, 1);
  assert.equal(queue.length, 1);
  queue.shift()();
  assert.equal(commits, 2);
  updates.request();
  updates.dispose();
  queue.shift()();
  assert.equal(commits, 2);
});

test("failed model library batches still release their pending render", () => {
  const {FrameUpdates} = require("../../resources/web/model_library/library-state.js");
  const queue = [];
  let commits = 0;
  const updates = new FrameUpdates(fn => queue.push(fn), () => ++commits);
  assert.throws(() => updates.batch(() => { updates.request(); throw new Error("bad message"); }));
  assert.equal(queue.length, 1);
  queue.shift()();
  assert.equal(commits, 1);
});

test("a rejected frame post preserves changes for the next render request", () => {
  const {FrameUpdates} = require("../../resources/web/model_library/library-state.js");
  const queue = [];
  let reject = true, commits = 0;
  const updates = new FrameUpdates(callback => {
    if (reject) throw new Error("frame post rejected");
    queue.push(callback);
  }, () => ++commits);
  assert.throws(() => updates.request(), /frame post rejected/);
  reject = false;
  updates.request();
  updates.request();
  assert.equal(queue.length, 1);
  queue.shift()();
  assert.equal(commits, 1);
});

// Execute the installed script and its real event handlers. This small DOM
// adapter supplies elements only; it does not duplicate page/bridge behavior.
function installedPage() {
  const fs = require("node:fs"), path = require("node:path"), vm = require("node:vm");
  class Element {
    constructor(tag = "div") {
      this.tagName = tag; this.children = []; this.dataset = {}; this.style = {};
      this.attributes = {}; this.hidden = false; this.className = ""; this.value = "";
      this.classList = { toggle: (name, active) => {
        const names = new Set(this.className.split(/\s+/).filter(Boolean));
        if (active) names.add(name); else names.delete(name);
        this.className = [...names].join(" ");
      }};
    }
    set textContent(text) { this.children = []; this.text = String(text); }
    get textContent() { return (this.text || "") + this.children.map(x => x.textContent ?? String(x)).join(""); }
    append(...values) { for (const value of values) { if (typeof value === "object") value.parent = this; this.children.push(value); } }
    prepend(value) { value.parent = this; this.children.unshift(value); }
    replaceChildren(...values) { this.children = []; this.text = ""; this.append(...values); }
    setAttribute(key, value) { this.attributes[key] = String(value); }
    getAttribute(key) { return this.attributes[key] ?? null; }
    removeAttribute(key) { delete this.attributes[key]; }
    contains(value) { return value === this || this.children.some(x => x.contains?.(value)); }
    querySelector(selector) {
      for (const value of this.children) {
        if (typeof value !== "object") continue;
        if (selector.startsWith(".") ? value.className?.split(" ").includes(selector.slice(1)) : value.tagName === selector) return value;
        const nested = value.querySelector?.(selector); if (nested) return nested;
      }
      return null;
    }
    remove() { if (this.parent) this.parent.children = this.parent.children.filter(x => x !== this); }
    get options() { return this.children; }
    getBoundingClientRect() { return {right: 240, bottom: 180}; }
    focus() {}
  }
  const directory = path.resolve(__dirname, "../../resources/web/model_library");
  const html = fs.readFileSync(path.join(directory, "index.html"), "utf8");
  const ids = new Map([...html.matchAll(/id="([^"]+)"/g)].map(x => [x[1], new Element()]));
  ids.get("detail").hidden = true;
  ids.get("publication").hidden = true;
  const scopes = ["mine", "library"].map(scope => { const node = new Element("button"); node.dataset.scope = scope; return node; });
  const frames = [], timers = [], sent = [];
  const window = { libraryState: require("../../resources/web/model_library/library-state.js"),
     wx: {postMessage: text => sent.push(JSON.parse(text))},
     libraryViewer: { close() {}, async open() { return {vertices: 3, triangles: 1}; } } };
  window.requestAnimationFrame = function(callback) {
    assert.equal(this, window, "the browser frame API requires its Window receiver");
    frames.push(callback);
  };
  const document = {getElementById: id => { assert.ok(ids.has(id), `installed id ${id}`); return ids.get(id); },
    createElement: tag => new Element(tag), createTextNode: text => ({textContent: text}), addEventListener() {},
    querySelectorAll: selector => selector === "[data-scope]" ? scopes : []};
  const context = vm.createContext({
    window, document, innerWidth: 1440, innerHeight: 860,
     requestAnimationFrame: window.requestAnimationFrame, atob,
    setTimeout: callback => { timers.push(callback); return timers.length; }, clearTimeout() {},
  });
  for (const script of ["publication.js", "library.js"])
    vm.runInContext(fs.readFileSync(path.join(directory, script), "utf8"), context, {filename: script});
  let doc = 1, account = "anonymous", generation = 0;
  const receive = value => window.modelLibraryReceive({documentGeneration: doc, accountTag: account,
    accountGeneration: generation, requestGeneration: sent.at(-1)?.requestGeneration || 0, ...value});
  function handshake(nextDoc = 1) {
    doc = nextDoc;
    window.modelLibraryReceive({type: "init", nonce: `nonce-${doc}`, documentGeneration: doc});
    assert.equal(sent.at(-1).command, "ready");
  }
  function login(tag = "account", nextGeneration = 1, avatarData = "") {
    account = tag; generation = nextGeneration;
    receive({type: "account", signedIn: tag !== "anonymous", name: "用户", projectAvailable: true, avatarData});
  }
  function flush() { let budget = 20; while (frames.length && budget--) frames.shift()(); assert.ok(budget > 0); }
  return {ids, scopes, sent, receive, handshake, login, flush, viewer: window.libraryViewer};
}

const scriptCard = {id: "model-one", versionId: "version-one", version: 1,
  title: "真实模型", category: "", author: {displayName: "作者"}};

test("publication advances to review before it can submit, and drops the form on an account switch", () => {
  const page = installedPage();
  const get = (id) => page.ids.get(id);
  page.handshake();
  page.login();
  const form = {title: "", tags: [], configurations: []};
  const file = {key: "1", kind: "model", name: "sample.stl", state: "ready", included: true};
  const base = {type: "publication", active: true, available: true, session: 7, formRevision: 1, form,
    capabilities: {maxModelBytes: 104857600, maxMediaBytes: 20971520, maxGalleryImages: 9,
      modelFormats: {stl: "model/stl"}, imageFormats: {png: "image/png"}, attachmentFormats: {pdf: "application/pdf"}},
    taxonomy: {categories: [{slug: "general", label: "综合"}]}, files: [file]};
  page.receive({...base, step: 1});
  assert.equal(get("publication").hidden, false);
  assert.equal(get("listing").hidden, true);
  assert.match(get("publishAttachmentHint").textContent, /\.pdf/);
  get("publishNext").onclick();
  assert.equal(page.sent.at(-1).action, "next");
  page.receive({...base, step: 2});
  get("publishTitle").value = "测试模型";
  get("publishTags").value = "桌面, 打印";
  page.receive({type: "account", signedIn: false, refreshing: true, projectAvailable: true});
  page.receive({...base, step: 2, available: false, refreshing: true, error: "请求未完成"});
  assert.equal(get("publishLogin").hidden, true);
  assert.match(get("publishNotice").textContent, /正在恢复登录/);
  assert.equal(get("publishNext").disabled, true);
  page.login();
  page.receive({...base, step: 2});
  assert.equal(get("publication").hidden, false);
  assert.equal(get("publishTitle").value, "测试模型");
  assert.equal(get("publishNext").disabled, false);
  get("publishNext").onclick();
  assert.equal(page.sent.at(-1).action, "preview");
  assert.deepEqual(page.sent.at(-1).form.tags, ["桌面", "打印"]);
  assert.equal(page.sent.some(command => command.action === "publish"), false);
  page.receive({...base, step: 3, form: {...form, title: "测试模型"}, previewKey: "1", previewRevision: 2});
  assert.equal(get("publishReviewTitle").textContent, "测试模型");
  get("publishNext").onclick();
  assert.equal(page.sent.at(-1).action, "publish");
  page.receive({...base, step: 3, unresolved: true, previewKey: "1", previewRevision: 2});
  assert.equal(get("publishSave").disabled, true);
  assert.equal(get("publishNext").textContent, "核对发布结果");
  assert.equal(get("publishBack").disabled, false);
  get("publishBack").onclick();
  assert.equal(page.sent.at(-1).action, "close");
  page.login("new-account", 2);
  assert.equal(get("publication").hidden, true);
  assert.equal(get("publishTitle").value, "");
  assert.equal(get("listing").hidden, false);
});

test("publication can retry a failed model update before file or draft actions become available", () => {
  const page = installedPage();
  const get = (id) => page.ids.get(id);
  page.handshake();
  page.login();
  page.receive({type: "publication", active: true, available: true, updating: true, session: 7,
    step: 1, error: "恢复失败", restorePending: true, form: {}, formRevision: 1,
    capabilities: {maxGalleryImages: 9}, files: [{key: "1", kind: "model", state: "ready", included: true}]});
  assert.equal(get("publishRetrySettings").hidden, false);
  assert.equal(get("publishRetrySettings").textContent, "重试恢复模型");
  assert.equal(get("publishAddModel").disabled, true);
  assert.equal(get("publishOpenCloud").disabled, true);
  assert.equal(get("publishSave").disabled, true);
  assert.equal(get("publishNext").disabled, true);
  get("publishRetrySettings").onclick();
  assert.equal(page.sent.at(-1).action, "load");
});

test("publication distinguishes retrying confirmation from retransmitting a file", () => {
  const page = installedPage();
  page.handshake();
  page.login();
  const file = {key: "1", kind: "model", name: "sample.stl", total: 10, retry: true};
  const base = {type: "publication", active: true, available: true, session: 7, step: 1, form: {}};
  const rows = page.ids.get("publishModels");
  page.receive({...base, files: [{...file, state: "failed", sent: 10, retryCheck: true}]});
  assert.match(rows.textContent, /确认未完成/);
  rows.querySelector(".publish-file-actions").children.at(-1).onclick();
  assert.equal(page.sent.at(-1).action, "retryFile");
  assert.equal(page.sent.at(-1).file, file.key);
  page.receive({...base, files: [{...file, state: "reconciling", sent: 10, retryCheck: true}]});
  assert.match(rows.textContent, /正在核对已传文件/);
  assert.equal(rows.querySelector("progress").value, 1);
  rows.querySelector("button").onclick();
  assert.equal(page.sent.at(-1).action, "cancelFile");
  page.receive({...base, files: [{...file, state: "failed", sent: 4, error: "传输连续 60 秒无进展"}]});
  assert.match(rows.textContent, /上传失败/);
  assert.match(rows.textContent, /传输连续 60 秒无进展/);
  assert.doesNotMatch(rows.textContent, /重试确认/);
});

test("installed Markdown renders only registered images and escapes raw HTML", () => {
  const fs = require("node:fs"), path = require("node:path"), vm = require("node:vm");
  const window = {};
  vm.runInNewContext(fs.readFileSync(path.resolve(__dirname, "../../resources/web/model_library/description.bundle.js"), "utf8"), {window});
  const container = {classList: {add() {}}};
  const id = "11111111-1111-4111-8111-111111111111";
  window.libraryDescription.render(container,
    "## 说明\n\n<script>alert(1)</script>\n\n![上传图](media://" + id + ")\n\n![远程图](https://example.com/file.png)",
    new Map([[id, "data:image/png;base64,AAAA"]]));
  assert.match(container.innerHTML, /<h2>说明<\/h2>/);
  assert.match(container.innerHTML, /&lt;script&gt;/);
  assert.equal((container.innerHTML.match(/<img /g) || []).length, 1);
  assert.doesNotMatch(container.innerHTML, /example\.com/);
});
function scriptDetail() {
  return { ...scriptCard, publicInteraction: true, description: "模型说明", author: {displayName: "作者"},
    version: {id: "version-one", version: 1, licenseName: "CC0", licenseDescription: "许可说明"},
    versions: [{id: "version-one", version: 1, status: "published"}], access: {allowed: true},
    files: [{id: "file-one", filename: "model.glb", size: 8}] };
}
function downloadState(page, command, phase, update, fields = {}) {
  page.receive({type: "downloadState", key: command.key, file: command.file,
    downloadRequest: command.requestGeneration, downloadUpdate: update, phase, done: 0, total: 8, ...fields});
}

test("installed page renders its first empty state and then a populated catalog in browser frames", () => {
  const page = installedPage();
  page.handshake();page.login("anonymous", 0);page.flush();
  assert.equal(page.ids.get("empty").hidden, false);
  assert.equal(page.ids.get("emptyText").textContent, "暂无模型");
  page.receive({type: "taxonomy", value: {categories: [{slug: "art", label: "艺术与设计"}]}});
  page.receive({type: "catalog", items: [scriptCard], replace: true, hasMore: false});page.flush();
  assert.match(page.ids.get("filters").textContent, /艺术与设计/);
  assert.equal(page.ids.get("empty").hidden, true);
  assert.equal(page.ids.get("grid").children.length, 1);
});

test("installed page handshakes before rendering public and owned catalogs and keeps successful lists after errors", () => {
  const page = installedPage();page.handshake();page.login("anonymous", 0);
  page.receive({type: "catalog", items: [scriptCard], replace: true, hasMore: false});page.flush();
  assert.equal(page.ids.get("grid").children.length, 1);
  assert.match(page.ids.get("grid").textContent, /真实模型/);
  page.receive({type: "error", message: "分类暂不可用"});page.flush();
  assert.equal(page.ids.get("grid").children.length, 1);
  page.login();page.scopes[0].onclick();
  assert.equal(page.sent.at(-1).scope, "mine");
  const query = page.sent.at(-1);
  page.receive({type: "catalog", items: [{...scriptCard, owned: true, status: "draft", visibility: "private"}], replace: true});page.flush();
  assert.match(page.ids.get("grid").textContent, /草稿 · 私有/);
  page.receive({type: "catalog", requestGeneration: query.requestGeneration - 1, items: [], replace: true});page.flush();
  assert.equal(page.ids.get("grid").children.length, 1);
  page.receive({type: "account", accountTag: "obsolete", accountGeneration: 0});page.flush();
  assert.equal(page.ids.get("grid").children.length, 1);
});

test("a single file starts directly with manifest bytes and can be cancelled and retried in place", () => {
  const page=installedPage();page.handshake();page.login();
  page.receive({type: "catalog", items: [scriptCard], replace: true});page.flush();
  page.ids.get("grid").querySelector("button").onclick();
  assert.equal(page.sent.at(-1).command, "detail");
  assert.equal(page.sent.at(-1).key, "model-one:version-one");
  const value = scriptDetail();
  value.versions.push({id: "version-two", version: 2, status: "published"});
  value.files[0].size = String(22.5 * 1048576);
  page.receive({type: "detail", key: "model-one:version-one", value});
  assert.equal(page.ids.get("downloadDetail").disabled, true);
  page.receive({type: "fileActions", key: "model-one:version-one", files: {}});
  page.ids.get("downloadDetail").onclick();
  const download=page.sent.at(-1);assert.equal(download.command, "download");assert.equal(download.file, "file-one");
  assert.equal(download.nonce, "nonce-1");assert.equal(download.accountTag, "account");
  assert.equal(download.key, "model-one:version-one");
  assert.equal(page.ids.get("downloadBytes").textContent, "0.0MB/22.5MB");
  downloadState(page, download, "transfer", 1, {done: Math.round(12.1 * 1048576), total: 22.5 * 1048576});
  page.receive({type: "loading", active: false});
  assert.equal(page.ids.get("downloadBytes").textContent, "12.1MB/22.5MB");
  assert.equal(page.ids.get("downloadFeedback").hidden, false);
  assert.equal(page.ids.get("app").inert, false);
  page.ids.get("cancelDownload").onclick();
  assert.equal(page.sent.at(-1).command, "cancelDownload");
  assert.equal(page.sent.at(-1).downloadRequest, download.requestGeneration);
  downloadState(page, download, "cancelled", 3, {done: Math.round(12.1 * 1048576), total: 22.5 * 1048576});
  downloadState(page, download, "verify", 2);
  assert.equal(page.ids.get("downloadPhase").textContent, "已取消下载");
  page.ids.get("retryDownload").onclick();
  const retry = page.sent.at(-1);
  assert.equal(retry.file, download.file);
  assert.ok(retry.requestGeneration > download.requestGeneration);
  downloadState(page, download, "complete", 4, {actions: {open:true, import:true}});
  assert.equal(page.ids.get("openDownloaded").disabled, true);
  downloadState(page, retry, "failed", 1, {message:"网络连接中断"});
  assert.equal(page.ids.get("downloadPhase").textContent, "网络连接中断");
  assert.equal(page.ids.get("retryDownload").hidden, false);
  page.login("anonymous", 2);
  assert.equal(page.ids.get("downloadFeedback").hidden, true);
  page.handshake(2);page.login("anonymous", 2);
  page.receive({type: "catalog", documentGeneration: 1, items: [scriptCard], replace: true});page.flush();
  assert.equal(page.ids.get("grid").children.length, 0);
});

test("the page waits for the selected file size and keeps the preview during same-account refresh", async () => {
  const page = installedPage();page.handshake();page.login();
  const key = "model-one:version-one";
  const value = scriptDetail();delete value.files[0].size;
  let closed = 0;
  page.viewer.close = () => ++closed;
  page.receive({type: "detail", key, value});
  page.receive({type: "fileActions", key, files: {}});
  page.receive({type: "geometryBegin", key, epoch: 3, total: 20});
  page.receive({type: "geometryChunk", key, epoch: 3, offset: 0, data: Buffer.alloc(20).toString("base64")});
  page.receive({type: "geometryEnd", key, epoch: 3});
  await Promise.resolve();
  assert.equal(page.ids.get("viewer").hidden, false);
  const before = closed;
  page.ids.get("detailSidebar").scrollTop = 230;
  page.ids.get("detailContent").scrollTop = 130;
  page.ids.get("downloadPreview").onclick();
  const download = page.sent.at(-1);
  assert.equal(page.ids.get("downloadPhase").textContent, "正在获取文件大小…");
  assert.equal(page.ids.get("downloadBytes").textContent, "");
  assert.equal(page.ids.get("downloadProgress").getAttribute("value"), null);
  const size = 32 * 1048576;
  downloadState(page, download, "transfer", 1, {total: size});
  page.receive({type: "account", signedIn: false, refreshing:true});
  downloadState(page, download, "refreshing", 2, {total: size});
  page.receive({type: "account", signedIn: true});
  downloadState(page, download, "checking", 3, {total: size});
  assert.equal(page.ids.get("downloadBytes").textContent, "0.0MB/32.0MB");
  downloadState(page, download, "registering", 4, {done: size, total: size});
  page.receive({type: "account", signedIn: false, refreshing:true});
  assert.equal(page.ids.get("downloadBytes").textContent, "32.0MB/32.0MB");
  assert.equal(page.ids.get("downloadPhase").textContent, "正在登记本地模型…");
  page.receive({type: "account", signedIn: true});
  page.ids.get("recommendationsTab").onclick();
  downloadState(page, download, "complete", 5, {done: size, total: size, actions: {open:true, import:true}});
  assert.equal(page.ids.get("downloadPhase").textContent, "下载完成");
  assert.equal(page.ids.get("openDownloaded").disabled, false);
  assert.equal(page.ids.get("detail").hidden, false);
  assert.equal(page.ids.get("detailSidebar").scrollTop, 230);
  assert.equal(page.ids.get("detailContent").scrollTop, 130);
  assert.equal(page.ids.get("viewer").hidden, false);
  assert.equal(closed, before);
  page.receive({type: "account", signedIn: false, loginRequired:true});
  assert.equal(page.ids.get("downloadLogin").hidden, false);
  page.login("another-account", 2);
  assert.equal(page.ids.get("detail").hidden, true);
  assert.equal(page.ids.get("downloadFeedback").hidden, true);
});

test("downloaded detail restores actions only for registered files in the selected version", () => {
  const page = installedPage();
  page.handshake();page.login();
  const key = "model-one:version-one";
  const value = scriptDetail();
  value.files.push({id: "file-two", filename: "model.3mf", size: 10});
  page.receive({type: "detail", key, value});
  page.receive({type: "fileActions", key, files: {}});
  page.ids.get("files").querySelector("button").onclick();
  assert.equal(page.sent.at(-1).file, "file-one");
  const download = page.sent.at(-1);
  downloadState(page, download, "registering", 1, {done:8});
  assert.equal(page.ids.get("app").inert, false);
  assert.equal(page.ids.get("openDownloaded").disabled, true);
  assert.equal(page.ids.get("downloadComplete").hidden, true);
  page.receive({type: "fileActions", key: "model-one:other-version", files: {"file-one": {open:true, import:true}}});
  assert.equal(page.ids.get("openDownloaded").disabled, true);
  downloadState(page, download, "complete", 2, {done:8, actions: {open:true, import:true}});
  assert.equal(page.ids.get("openDownloaded").disabled, false);
  assert.equal(page.ids.get("app").inert, false);
  page.ids.get("openDownloaded").onclick();
  assert.equal(page.sent.at(-1).command, "fileAction");
  assert.equal(page.sent.at(-1).file, "file-one");
  assert.equal(page.sent.at(-1).action, "open");

  page.ids.get("back").onclick();
  page.receive({type: "detail", key, value});
  page.receive({type: "fileActions", key, files: {"file-two": {open:false, import:true}}});
  assert.equal(page.ids.get("openDownloaded").disabled, true);
  assert.equal(page.ids.get("importDownloaded").disabled, false);
  page.ids.get("importDownloaded").onclick();
  assert.equal(page.sent.at(-1).file, "file-two");
  assert.equal(page.sent.at(-1).action, "import");
  page.receive({type: "fileActions", key, files: {}, missing: ["file-two"]});
  assert.equal(page.ids.get("importDownloaded").disabled, true);
  assert.equal(page.ids.get("downloadComplete").hidden, true);
  assert.equal(page.ids.get("downloadDetail").disabled, false);
  assert.match(page.ids.get("downloadIssue").textContent, /文件缺失/);
});

test("downloaded files disable downloads and keep version and file selection available", () => {
  const page = installedPage();
  page.handshake();page.login();
  const key = "model-one:version-one";
  const value = scriptDetail();
  value.versions.push({id: "version-two", version: 2, status: "published"});
  value.files.push({id: "file-two", filename: "model.3mf", size: 10});
  page.receive({type: "detail", key, value});
  const files = page.ids.get("files");
  page.receive({type: "fileActions", key, files: {"file-one": {open:true, import:true}}});
  assert.equal(files.children[0].querySelector("button"), null);
  assert.equal(files.children[0].querySelector(".file-status").textContent, "已下载");
  assert.equal(files.children[1].querySelector("button").disabled, false);
  assert.equal(page.ids.get("downloadDetail").disabled, false);
  assert.equal(page.ids.get("downloadDetail").textContent, "选择文件");
  const beforeChoose = page.sent.length;
  page.ids.get("downloadDetail").onclick();
  assert.equal(page.sent.length, beforeChoose);
  assert.equal(page.ids.get("filePanel").hidden, false);
  files.children[1].querySelector("button").onclick();
  assert.equal(page.sent.at(-1).file, "file-two");
  downloadState(page, page.sent.at(-1), "complete", 1, {done:10, total:10, actions: {open:false, import:true}});
  const sent = page.sent.length;
  for (const id of ["downloadPreview", "downloadDetail"]) {
    const button = page.ids.get(id);
    assert.equal(button.disabled, true);
    assert.equal(button.textContent, "已下载");
    button.onclick();
  }
  assert.equal(page.sent.length, sent);
  assert.equal(page.ids.get("filePanel").hidden, false);
  files.children[0].querySelector("button").onclick();
  assert.equal(page.sent.length, sent);
  page.ids.get("openDownloaded").onclick();
  assert.equal(page.sent.at(-1).file, "file-one");
  assert.equal(page.sent.at(-1).command, "fileAction");
  const versions = page.ids.get("versions");
  versions.value = "version-two";
  versions.onchange();
  assert.equal(page.sent.at(-1).key, "model-one:version-two");
  assert.equal(page.ids.get("openDownloaded").disabled, true);
});

test("native model import shows page progress and allows another attempt after cancellation", () => {
  const page = installedPage();
  page.handshake();page.login();
  const key = "model-one:version-one";
  const value = scriptDetail();
  value.files[0].filename = "model.3mf";
  page.receive({type: "detail", key, value});
  page.receive({type: "fileActions", key, files: {"file-one": {open:false, import:true}}});
  const action = page.ids.get("importDownloaded");
  action.onclick();
  assert.equal(page.sent.at(-1).action, "import");
  page.receive({type: "loading", active: true, importPercent: 40, cancelable: true, stage: "正在导入切片…"});
  assert.equal(page.ids.get("bytes").textContent, "40%");
  assert.equal(page.ids.get("app").inert, true);
  page.ids.get("cancel").onclick();
  assert.equal(page.sent.at(-1).command, "cancel");
  page.receive({type: "loading", active: false});
  assert.equal(page.ids.get("app").inert, false);
  assert.equal(action.disabled, false);
  action.onclick();
  assert.equal(page.sent.at(-1).file, "file-one");
  page.receive({type: "loading", active: true, importPercent: 99, cancelable: false, stage: "正在放置到打印盘…"});
  assert.equal(page.ids.get("app").inert, true);
  assert.equal(page.ids.get("cancel").hidden, true);
});

test("more results and a detail round trip keep the current library scroll position", () => {
  const page = installedPage();
  page.handshake();page.login();
  page.receive({type: "catalog", replace: true, hasMore: true, offset: 0, items: [scriptCard]});
  page.flush();
  const list = page.ids.get("listing");
  list.scrollTop = 640;
  page.ids.get("more").onclick();
  assert.equal(page.sent.at(-1).query.offset, "24");
  page.receive({type: "error", message: "请重试"});
  page.ids.get("more").onclick();
  assert.equal(page.sent.at(-1).query.offset, "24");
  page.receive({type: "catalog", replace: false, offset: 24, items: []});
  page.flush();
  assert.equal(list.scrollTop, 640);
  page.ids.get("grid").querySelector("button").onclick();
  page.receive({type: "detail", key: "model-one:version-one", value: scriptDetail()});
  list.scrollTop = 0;
  page.ids.get("back").onclick();
  assert.equal(list.scrollTop, 640);
  page.ids.get("format").value = "3mf";
  page.ids.get("format").onchange();
  assert.equal(page.sent.at(-1).query.format, "3mf");
  assert.equal(list.scrollTop, 0);
});

test("recommendation tabs retain the preview and route the selected recommendation", () => {
  const page = installedPage();
  page.handshake();page.login();
  const key = "model-one:version-one";
  page.receive({type: "detail", key, value: scriptDetail()});
  page.receive({type: "recommendations", key, value: {items: [
    { ...scriptCard, id: "recommended", versionId: "specific-version", title: "推荐模型" },
  ]}});
  const preview = page.ids.get("viewer");
  preview.hidden = false;
  page.ids.get("recommendationsTab").onclick();
  assert.equal(preview.hidden, false);
  assert.equal(page.ids.get("recommendationsPanel").hidden, false);
  page.ids.get("recommendations").querySelector("button").onclick();
  assert.equal(page.sent.at(-1).command, "detail");
  assert.equal(page.sent.at(-1).key, "recommended:specific-version");
});

test("the live preview replaces its cover and the image toggle restores it", async () => {
  const page = installedPage();
  page.handshake();page.login();
  const key = "model-one:version-one";
  page.receive({type: "detail", key, value: scriptDetail()});
  const cover = page.ids.get("hero");
  assert.equal(cover.hidden, false);
  page.receive({type: "geometryBegin", key, epoch: 6, total: 20});
  page.receive({type: "geometryChunk", key, epoch: 6, offset: 0, data: Buffer.alloc(20).toString("base64")});
  page.receive({type: "geometryEnd", key, epoch: 6});
  await Promise.resolve();
  assert.equal(cover.hidden, true);
  assert.equal(page.ids.get("viewer").hidden, false);
  page.ids.get("closeGeometry").onclick();
  assert.equal(cover.hidden, false);
  assert.equal(page.ids.get("viewer").hidden, true);
});

test("personal tabs request online records and never render local history", () => {
  const page = installedPage();
  page.handshake();
  page.login("anonymous", 0);
  page.scopes[0].onclick();
  page.flush();

  const filters = page.ids.get("filters");
  assert.deepEqual(filters.children.map(button => button.textContent),
    ["全部", "我的模型", "点赞", "收藏", "下载", "浏览历史"]);
  assert.equal(page.ids.get("emptyLogin").hidden, false);
  filters.children[1].onclick();
  page.flush();
  assert.equal(page.sent.at(-1).filter, "models");
  assert.equal(page.ids.get("emptyLogin").hidden, false);

  page.login();
  page.receive({type: "local", revision: 15, items: [local]});
  page.receive({type: "catalog", items: [owned[1], local, activity, owned[0]], replace: true});
  page.flush();
  const grid = page.ids.get("grid");
  assert.deepEqual(grid.children.map(card => card.dataset.key), ["draft:v2", "published:v1"]);
  assert.match(grid.textContent, /草稿 · 私有/);
  assert.equal(page.ids.get("emptyLogin").hidden, true);

  filters.children[2].onclick();
  assert.equal(page.sent.at(-1).filter, "likes");
  page.receive({type: "catalog", items: [activity], replace: true});
  page.flush();
  assert.deepEqual(grid.children.map(card => card.dataset.key), ["other:v1"]);
});

test("only owned cards use the current account avatar and account changes clear previous cards", () => {
  const page = installedPage();
  const first = "data:image/png;base64,AAAA";
  const next = "data:image/png;base64,AQID";
  const author = "data:image/png;base64,BAUG";
  page.handshake();
  page.login("account", 1, first);
  page.scopes[0].onclick();
  page.receive({type: "catalog", items: [
    {...scriptCard, title: "自有作品", owned: true, author: {displayName: "我"}},
    {...scriptCard, id: "by-other", title: "收藏作品", author: {displayName: "作者", avatarUrl: author}},
  ], replace: true});
  page.flush();
  const grid = page.ids.get("grid");
  const [mine, other] = grid.children;
  const avatarOf = node => node.querySelector(".avatar").querySelector("img");
  const otherImage = avatarOf(other);
  assert.equal(otherImage.src, author);
  assert.equal(avatarOf(mine).src, first);

  page.login("account", 1, next);
  page.flush();
  assert.ok(grid.children.includes(mine));
  assert.equal(avatarOf(mine).src, next);
  assert.equal(avatarOf(other), otherImage);

  page.login("another-account", 2);
  page.receive({type: "catalog", accountTag: "account", accountGeneration: 1,
    items: [{...scriptCard, owned: true}], replace: true});
  page.flush();
  assert.equal(grid.children.length, 0);
});

test("public card menus always open the selected version's details", () => {
  const page = installedPage();
  page.handshake();
  page.login("account", 1, "data:image/png;base64,AAAA");
  page.receive({type: "downloadedVersions", keys: [scriptCard.id + ":" + scriptCard.versionId]});
  const authorAvatar = "data:image/png;base64,AQID";
  const firstVersion = {...scriptCard, author: {...scriptCard.author, avatarUrl: authorAvatar}};
  const otherVersion = {...firstVersion, version: 2, versionId: "version-two"};
  page.receive({type: "catalog", items: [firstVersion, otherVersion], replace: true});
  page.flush();
  const [downloaded, publicCard] = page.ids.get("grid").children;
  assert.match(downloaded.textContent, /已下载/);
  assert.doesNotMatch(publicCard.textContent, /已下载/);
  const menu = page.ids.get("menu");
  for (const [card, versionId] of [[downloaded, scriptCard.versionId], [publicCard, otherVersion.versionId]]) {
    assert.equal(card.querySelector(".avatar").querySelector("img").src, authorAvatar);
    card.querySelector(".menu-button").onclick({stopPropagation() {}});
    assert.deepEqual(menu.children.map(button => button.textContent), ["模型详情"]);
    menu.children[0].onclick();
    assert.equal(menu.hidden, true);
    assert.equal(page.sent.at(-1).command, "detail");
    assert.equal(page.sent.at(-1).key, `${scriptCard.id}:${versionId}`);
  }
});
