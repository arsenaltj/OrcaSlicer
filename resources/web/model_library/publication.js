/* Presentation for the installed model-library WebView. Native code owns file and API operations. */
(() => {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const steps = ["上传模型文件", "填写资料与配置", "发布并预览"];
  const fileStatus = { checking: "正在校验", confirming: "正在确认上传", reconciling: "正在核对已传文件",
    uploading: "上传中…", queued: "等待上传", failed: "上传失败", cancelled: "已取消" };
  const labels = { original: "原创模型", remix: "二创模型", shared: "转载模型", public: "公开", private: "私有",
    free: "免费", member: "会员", purchase: "购买", personal: "仅限个人使用", cc0: "CC0" };
  const fields = { title: "publishTitle", sourceKind: "publishSource", category: "publishCategory",
    visibility: "publishVisibility", access: "publishAccess", licenseId: "publishLicense", description: "publishDescription" };
  const activeFile = (file) => ["queued", "reconciling", "uploading", "confirming", "checking"].includes(file.state);
  const asset = (name) => "publication-assets/" + name;
  const image = (src, css = "") => {
    const img = document.createElement("img");
    img.src = src;
    img.alt = "";
    img.className = css;
    return img;
  };
  const option = (value, name) => {
    const node = document.createElement("option");
    node.value = value;
    node.textContent = name;
    return node;
  };
  const sizeLabel = (size) => size >= 1048576
    ? (size / 1048576).toFixed(1).replace(/\.0$/, "") + " MiB"
    : Math.max(1, Math.round(size / 1024)) + " KiB";

  function create({ send, el, entered, exited, profile }) {
    let state = null, fieldsRevision = -1, localForm = {}, drawer = "", focusReturn = null;
    let previewRevision = 0, previewStatus = "", selection = new Set();
    const images = new Map(), cloudImages = new Map(), rowNodes = new Map();
    const transfer = new window.libraryState.GeometryTransfer();
    const command = (action, args = {}) => state &&
      send("publication", { publicationSession: state.session, action, ...args });
    const button = (text, action, css = "") => {
      const node = el("button", css, text);
      node.type = "button";
      node.onclick = action;
      return node;
    };
    const ready = (kind) => (state?.files || []).filter((file) => file.kind === kind && file.state === "ready");
    const gallery = () => new Map(ready("image").filter((file) => file.included)
      .flatMap((file) => images.has(file.key) ? [[file.id, images.get(file.key)]] : []));

    function closeViewer() {
      transfer.reset();
      window.libraryViewer?.close();
      $("publishViewTools").hidden = true;
      $("publishViewer").hidden = true;
    }

    function showPreviewStatus(text, retry = false) {
      $("publishPreviewText").textContent = text;
      $("publishRetryPreview").hidden = !retry;
    }

    function readForm() {
      const result = { ...localForm };
      for (const [key, id] of Object.entries(fields)) result[key] = $(id).value;
      result.tags = $("publishTags").value.split(/[,，]/u).map((tag) => tag.trim()).filter(Boolean);
      result.configurations = localForm.configurations || [];
      return result;
    }

    function descriptionCounter() {
      const box = $("publishDescription");
      $("publishDescriptionCount").textContent = box.value.length + "/" + box.maxLength;
    }

    function setOptions(select, options, selected) {
      select.replaceChildren(...options.map(([value, title]) => option(value, title)));
      if (options.some(([value]) => value === selected)) select.value = selected;
    }

    function updateForm(form) {
      localForm = { ...form, configurations: (form?.configurations || []).map((config) => ({ ...config })) };
      const defaults = { sourceKind: "original", category: "general", visibility: "public", access: "free", licenseId: "personal" };
      for (const [key, id] of Object.entries(fields)) $(id).value = localForm[key] ?? defaults[key] ?? "";
      $("publishTags").value = (localForm.tags || []).join("，");
      $("publishDescription").maxLength = Math.max(500, $("publishDescription").value.length);
      descriptionCounter();
    }

    function renderConfigs() {
      const models = ready("model").filter((file) => file.configuration && /\.3mf$/i.test(file.name));
      $("publishConfigs").replaceChildren(...(localForm.configurations || []).map((config, index) => {
        const makeInput = (name, field, placeholder, kind = "input", options) => {
          const label = el("label", "", name);
          const control = el(kind);
          if (options) setOptions(control, options, config[field]);
          else {
            control.value = config[field] || "";
            control.placeholder = placeholder;
            control.maxLength = Math.max(kind === "textarea" ? 500 : 120, control.value.length);
          }
          control.oninput = control.onchange = () => { config[field] = control.value; };
          label.append(control);
          return label;
        };
        const box = el("section", "publish-config");
        const heading = el("div", "publish-config-heading", "打印配置 " + (index + 1));
        heading.append(button("移除", () => {
          localForm.configurations.splice(index, 1);
          renderConfigs();
        }));
        const top = el("div", "publish-fields"), bottom = el("div", "publish-fields two");
        top.append(makeInput("配置名称", "name", "请输入配置名称"), makeInput("适用打印机", "printer", "请输入打印机名称"),
          makeInput("配置文件", "fileId", "", "select", [["", "选择包含切片参数的 3MF"], ...models.map((file) => [file.id, file.name])]));
        bottom.append(makeInput("配置图片", "imageId", "", "select", [["", "无图片"], ...ready("image").map((file) => [file.id, file.name])]),
          makeInput("配置说明", "description", "填写配置说明", "textarea"));
        box.append(heading, top, bottom);
        return box;
      }));
    }

    function fileRow(file) {
      const isImage = file.kind === "image";
      const row = el("div", isImage ? "publish-image" : "publish-file-row");
      row.dataset.state = file.state;
      row.title = file.error || file.name;
      const thumbnail = images.get(file.key);
      const status = file.state === "failed" && file.retryCheck ? "确认未完成" : fileStatus[file.state];
      if (isImage) {
        if (thumbnail) row.append(image(thumbnail, "publish-image-thumb"));
        else {
          if (activeFile(file)) row.append(image(asset("loading.svg"), "publish-spinner"));
          row.append(el("span", "", status || "图片"));
        }
      } else {
        row.append(image(asset(file.state === "failed" ? "file-error.svg" : "file.svg")),
          el("span", "publish-file-name", file.name));
      }

      const actions = isImage ? row : el("div", "publish-file-actions");
      if (!isImage && status) actions.append(el("span", "publish-file-status", status));
      const remove = button(activeFile(file) ? "取消" : "移除",
        () => command(activeFile(file) ? "cancelFile" : "remove", { file: file.key }),
        isImage ? "publish-image-control" : "");
      if (isImage) {
        remove.setAttribute("aria-label", remove.textContent + " " + file.name);
        remove.replaceChildren(image(asset("close.svg")));
      }
      actions.append(remove);
      if (file.retry && ["failed", "cancelled"].includes(file.state))
        actions.append(button(file.retryCheck ? "重试确认" : "重试", () => command("retryFile", { file: file.key }),
          isImage ? "publish-image-retry" : ""));
      if (!isImage) row.append(actions);
      let bar;
      if (!isImage && activeFile(file)) {
        bar = el("progress");
        bar.setAttribute("aria-label", file.name + " 上传进度");
        bar.max = 1;
        row.append(bar);
      }
      if (!isImage && file.error) row.append(el("span", "publish-file-error", file.error));
      return { row, bar };
    }

    function renderFiles() {
      const groups = { model: [], image: [], attachment: [] };
      const keys = new Set();
      for (const file of state.files) {
        if (!groups[file.kind]) continue;
        keys.add(file.key);
        const signature = [file.state, file.error, file.retryCheck, images.has(file.key)].join("|");
        let current = rowNodes.get(file.key);
        if (current?.signature !== signature) {
          current = { ...fileRow(file), signature };
          rowNodes.set(file.key, current);
        }
        if (current.bar) {
          if (file.state === "checking" || file.state === "confirming") current.bar.value = 1;
          else if (!file.total) current.bar.removeAttribute("value");
          else current.bar.value = Math.min(file.sent, file.total) / file.total;
        }
        groups[file.kind].push(current.row);
      }
      for (const key of rowNodes.keys()) if (!keys.has(key)) {
        rowNodes.delete(key);
        images.delete(key);
      }
      for (const [kind, id] of [["model", "publishModels"], ["image", "publishImages"], ["attachment", "publishAttachments"]]) {
        const host = $(id), rows = groups[kind];
        if (host.children.length !== rows.length || rows.some((row, index) => host.children[index] !== row))
          host.replaceChildren(...rows);
      }
    }

    function showDrawer(type) {
      if (!drawer) focusReturn = document.activeElement;
      drawer = type;
      selection.clear();
      $("publishDrawerTitle").textContent = type === "cloud" ? "上传云文件" : "继续草稿";
      $("publishDrawer").hidden = $("publishScrim").hidden = false;
      $("publishDrawerClose").focus();
      for (const child of $("publication").children)
        if (child.id !== "publishDrawer" && child.id !== "publishScrim") child.inert = true;
      command(type, type === "cloud" ? { offset: 0 } : {});
      renderDrawer();
    }

    function closeDrawer() {
      if (!drawer) return;
      drawer = "";
      $("publishDrawer").hidden = $("publishScrim").hidden = true;
      for (const child of $("publication").children) child.inert = false;
      focusReturn?.focus();
      focusReturn = null;
      selection.clear();
    }

    function renderDrawer() {
      if (!drawer) return;
      const host = $("publishDrawerContent"), confirm = $("publishDrawerConfirm");
      host.replaceChildren();
      confirm.hidden = drawer !== "cloud";
      confirm.textContent = selection.size ? "确定 (" + selection.size + ")" : "确定";
      confirm.disabled = !selection.size || state.cloudBusy || !state.available;
      if (state.error) host.append(el("p", "", state.error));
      if (drawer === "drafts") {
        if (state.draftsBusy || state.busy === "restore") host.append(el("p", "", "正在读取草稿…"));
        else if (!state.drafts.length && !state.error) host.append(el("p", "", "暂无草稿"));
        for (const draft of state.drafts) {
          const row = button(draft.title || "未命名模型", () => command("restore", { file: draft.id }), "publish-draft");
          row.disabled = !!state.busy;
          row.append(el("small", "", draft.updatedAt?.slice(0, 10) || ""));
          host.append(row);
        }
        return;
      }
      if (state.cloudBusy) host.append(el("p", "", "正在读取云文件…"));
      else if (!state.cloud?.items?.length && !state.error) host.append(el("p", "", "此页暂无可选择的云模型"));
      const grid = el("div", "publish-cloud-grid");
      const selected = new Set(state.files.map((file) => file.id));
      for (const file of state.cloud?.items || []) {
        const row = button("", () => {
          if (selection.has(file.id)) selection.delete(file.id);
          else if (selection.size < 20) selection.add(file.id);
          row.setAttribute("aria-pressed", String(selection.has(file.id)));
          confirm.textContent = selection.size ? "确定 (" + selection.size + ")" : "确定";
          confirm.disabled = !selection.size;
        }, "publish-cloud-file");
        row.dataset.id = file.id;
        row.setAttribute("aria-pressed", String(selection.has(file.id) || selected.has(file.id)));
        row.disabled = selected.has(file.id) || state.cloudBusy;
        const cover = el("span", "publish-cloud-thumb");
        if (cloudImages.has(file.id)) cover.append(image(cloudImages.get(file.id)));
        cover.append(el("span", "", file.name.split(".").pop().toUpperCase()));
        row.append(cover, el("span", "publish-file-name", file.name), el("small", "",
          [file.createdAt?.slice(0, 10), sizeLabel(file.size)].filter(Boolean).join(" · ")));
        row.title = file.name;
        grid.append(row);
      }
      host.append(grid);
      const offset = state.cloud?.offset || 0, more = state.cloud?.more;
      const pager = el("div", "publish-pager");
      if (offset) pager.append(button("上一页", () => command("cloud", { offset: Math.max(0, offset - 100) })));
      if (Number.isInteger(more)) pager.append(button("下一页", () => command("cloud", { offset: more })));
      if (state.error) pager.append(button("重试", () => command("cloud", { offset })));
      host.append(pager);
    }

    function renderReview() {
      const form = state.form;
      const account = profile();
      const avatar = el("span", "avatar", account.name?.slice(0, 1) || "");
      if (account.avatar) avatar.replaceChildren(image(account.avatar));
      $("publishAuthor").replaceChildren(avatar, el("span", "", account.name || ""));
      $("publishReviewTitle").textContent = form.title;
      const category = state.taxonomy?.categories?.find((value) => value.slug === form.category)?.label;
      $("publishReviewTags").replaceChildren(...[labels[form.sourceKind], category, ...form.tags,
        labels[form.visibility], labels[form.access], labels[form.licenseId]].filter(Boolean).map((tag) => el("span", "tag", tag)));
      const media = gallery();
      const description = $("publishReviewDescription");
      if (window.libraryDescription) window.libraryDescription.render(description, form.description, media);
      else description.textContent = form.description;
      const poster = media.get(form.coverId) || media.values().next().value;
      if (poster) $("publishPoster").src = poster;
      $("publishPoster").hidden = !poster || !$("publishViewer").hidden;
      $("publishReviewConfigurations").replaceChildren(...form.configurations.map((config) =>
        el("p", "", [config.name, config.printer].filter(Boolean).join(" · "))));
      setOptions($("publishPreviewFile"), ready("model").filter((file) => file.included).map((file) => [file.key, file.name]), state.previewKey);
    }

    function render(previous) {
      const step = state.step, busy = !!state.busy, unavailable = !state.available;
      const blocked = busy || unavailable || state.restorePending || !state.capabilities;
      $("publishBack").textContent = "‹ " + (state.unresolved ? "退出发布" : steps[step - 1]);
      $("publishBack").disabled = busy;
      $("publishSteps").hidden = step === 3;
      [...$("publishSteps").children].forEach((item, index) => {
        if (index === step - 1) item.setAttribute("aria-current", "step");
        else item.removeAttribute("aria-current");
        item.classList.toggle("complete", index < step - 1);
      });
      $("publishUploads").hidden = step !== 1;
      $("publishFields").hidden = step !== 2;
      $("publishReview").hidden = step !== 3;
      $("publishFields").inert = busy || unavailable;
      $("publishDrafts").hidden = step !== 1 || state.updating;
      $("publishDrafts").disabled = blocked;
      $("publishSave").disabled = blocked || state.unresolved || state.files.some(activeFile);
      $("publishNotice").textContent = state.refreshing ? "正在恢复登录，请稍候…" : state.error || state.message || (busy ? {
        load: "正在读取发布设置…", restore: state.restorePending ? "正在恢复要更新的模型…" : "正在恢复草稿…",
        save: "正在保存草稿…", publish: "正在确认发布…"
      }[state.busy] : "");
      $("publishNotice").hidden = !$("publishNotice").textContent;
      $("publishNotice").dataset.error = String(!state.refreshing && !!state.error);
      $("publishLogin").hidden = !unavailable || !!state.refreshing;
      $("publishRetrySettings").hidden = unavailable || busy || (!!state.capabilities && !state.restorePending);
      $("publishRetrySettings").textContent = state.capabilities && state.restorePending ? "重试恢复模型" : "重新加载";
      const cap = state.capabilities || {};
      const formats = (values) => Object.keys(values || {}).map((ext) => "." + ext).join("、");
      if (state.capabilities) {
        $("publishModelHint").textContent = formats(cap.modelFormats) + "。单个文件最多 " + sizeLabel(cap.maxModelBytes);
        $("publishImageHint").textContent = formats(cap.imageFormats) + "。最多 " + cap.maxGalleryImages + " 张，单张最多 " + sizeLabel(cap.maxMediaBytes);
        $("publishAttachmentHint").textContent = formats(cap.attachmentFormats) + "。单个文件最多 " + sizeLabel(cap.maxMediaBytes);
      }
      for (const [id, kind, limit] of [["publishAddModel", "model", 20], ["publishOpenCloud", "model", 20],
        ["publishAddImage", "image", cap.maxGalleryImages], ["publishAddAttachment", "attachment", 10]])
        $(id).disabled = blocked || state.files.filter((file) => file.kind === kind).length >= limit;
      $("publishPrevious").textContent = step === 1 ? "取消" : "上一步";
      $("publishPrevious").disabled = busy || state.unresolved;
      $("publishNext").textContent = step === 1 ? "下一步" : step === 2 ? "发布并预览" : state.unresolved ? "核对发布结果" : "发布模型";
      $("publishNext").disabled = blocked ||
        (step === 1 && (!ready("model").some((file) => file.included) || state.files.some(activeFile)));
      if (!previous || previous.step !== step) $("publishBody").scrollTop = 0;
      if (step === 1) renderFiles();
      if (step === 2 && previous?.step !== 2) {
        renderConfigs();
        setOptions($("publishInsertImage"), [["", "插入图库图片"], ...ready("image").filter((file) => file.included).map((file) => [file.id, file.name])], "");
        $("publishInsertImage").disabled = $("publishInsertImage").options.length === 1;
      }
      if (step === 3) {
        if (previous?.step !== 3 || previewRevision !== state.previewRevision) {
          closeViewer();
          previewRevision = state.previewRevision;
          previewStatus = "waiting";
          showPreviewStatus("正在读取 3D 预览…");
        }
        if (state.error && !state.previewBusy && previewStatus === "waiting")
          showPreviewStatus("3D 预览暂不可用", true);
        renderReview();
      } else if (previous?.step === 3) closeViewer();
      renderDrawer();
    }

    function reset() {
      if (!state) return;
      closeDrawer();
      if (state.step === 3) closeViewer();
      state = null;
      fieldsRevision = -1;
      images.clear();
      cloudImages.clear();
      rowNodes.clear();
      for (const id of ["publishModels", "publishImages", "publishAttachments", "publishDrawerContent", "publishConfigs"])
        $(id).replaceChildren();
      $("publishPoster").removeAttribute("src");
      $("publication").hidden = true;
      updateForm({});
      exited();
    }

    function receive(message) {
      if (message.type === "publication") {
        if (!message.active) { reset(); return; }
        if (state && message.session !== state.session) reset();
        if (!state) {
          entered();
          $("publication").hidden = false;
          $("publishBack").focus();
        }
        const previous = state;
        state = message;
        if (message.formRevision !== fieldsRevision || (!previous?.capabilities && message.capabilities)) {
          fieldsRevision = message.formRevision;
          const categories = (message.taxonomy?.categories || []).map(({ slug, label }) => [slug, label]);
          setOptions($("publishCategory"), categories, message.form?.category || "general");
          updateForm(message.form || {});
          if (drawer === "drafts") closeDrawer();
        }
        render(previous);
        return;
      }
      if (!state || message.session !== state.session) return;
      if (message.type === "publicationImage" && window.libraryState.safeImage(message.data)) {
        images.set(message.key, message.data);
        if (state.step === 1) renderFiles();
        if (state.step === 3) renderReview();
      }
      if (message.type === "publicationCloudImage" && window.libraryState.safeImage(message.data)) {
        cloudImages.set(message.key, message.data);
        const card = [...$("publishDrawerContent").querySelectorAll(".publish-cloud-file")].find((node) => node.dataset.id === message.key);
        if (card) card.querySelector(".publish-cloud-thumb").prepend(image(message.data));
      }
      if (state.step !== 3 || message.key !== state.previewKey || message.epoch !== previewRevision) return;
      if (message.type === "publicationGeometryBegin") transfer.begin(message.key, message.epoch, message.total);
      if (message.type === "publicationGeometryChunk") transfer.append(message.key, message.epoch, message.offset, message.data);
      if (message.type === "publicationGeometryEnd") {
        const bytes = transfer.finish(message.key, message.epoch);
        if (!bytes || !window.libraryViewer) { showPreviewStatus("3D 预览暂不可用", true); return; }
        const revision = previewRevision;
        $("publishViewer").hidden = false;
        window.libraryViewer.open($("publishViewer"), bytes).then((info) => {
          if (!info || revision !== previewRevision || state?.step !== 3) return;
          previewStatus = "complete";
          $("publishPoster").hidden = true;
          $("publishViewTools").hidden = false;
          showPreviewStatus("");
        }).catch(() => {
          if (revision !== previewRevision || state?.step !== 3) return;
          closeViewer();
          renderReview();
          showPreviewStatus("3D 预览暂不可用", true);
        });
      }
    }

    $("publishViewTools").replaceChildren(...[...$("viewTools").children].map((control) => control.cloneNode(true)));
    $("publishBack").onclick = $("publishPrevious").onclick = () => command(state.step === 1 || state.unresolved ? "close" : "back");
    $("publishSave").onclick = () => command("save", { form: readForm() });
    $("publishNext").onclick = () => {
      if (state.step === 1) command("next");
      else if (state.step === 2) command("preview", { form: readForm() });
      else command("publish");
    };
    $("publishAddModel").onclick = () => command("choose", { kind: "model" });
    $("publishAddImage").onclick = () => command("choose", { kind: "image" });
    $("publishAddAttachment").onclick = () => command("choose", { kind: "attachment" });
    $("publishAddConfig").onclick = () => {
      if (!localForm.configurations) localForm.configurations = [];
      if (localForm.configurations.length >= 20) return;
      localForm.configurations.push({});
      renderConfigs();
    };
    $("publishDescription").oninput = descriptionCounter;
    $("publishInsertImage").onchange = () => {
      const select = $("publishInsertImage"), input = $("publishDescription");
      if (!select.value) return;
      const token = "![](media://" + select.value + ")";
      const start = input.selectionStart, end = input.selectionEnd;
      if (input.value.length + token.length - (end - start) <= input.maxLength) {
        input.setRangeText(token, start, end, "end");
        input.focus();
        descriptionCounter();
      }
      select.value = "";
    };
    $("publishOpenCloud").onclick = () => showDrawer("cloud");
    $("publishDrafts").onclick = () => showDrawer("drafts");
    $("publishDrawerClose").onclick = $("publishDrawerCancel").onclick = $("publishScrim").onclick = closeDrawer;
    $("publishDrawerConfirm").onclick = () => {
      if (command("selectCloud", { selection: [...selection] })) closeDrawer();
    };
    $("publishLogin").onclick = () => send("login");
    $("publishRetrySettings").onclick = () => command("load");
    $("publishPreviewFile").onchange = () => command("previewFile", { file: $("publishPreviewFile").value });
    $("publishRetryPreview").onclick = () => command("previewFile", { file: state.previewKey });
    document.addEventListener("keydown", (event) => {
      if (event.key === "Escape" && drawer) { event.preventDefault(); closeDrawer(); }
    });
    return { receive, reset, active: () => state !== null };
  }
  window.libraryPublication = { create };
})();
