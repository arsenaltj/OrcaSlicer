/* Pure presentation projection. It does not authorize or perform native operations. */
(function (root) {
  "use strict";
  function project(cloud, downloadedVersions, scope, filter) {
    const ownUploads = scope === "mine" && filter === "models";
    return cloud
      .filter((item) => !item.local && (!ownUploads || item.owned === true))
      .map((item) => {
        const key = item.id + ":" + item.versionId;
        return { ...item, key, downloaded: downloadedVersions.has(key) };
      });
  }
  function safeImage(value) {
    return (
      typeof value === "string" &&
      /^data:image\/(png|jpeg|webp|svg\+xml);base64,[A-Za-z0-9+/=]+$/.test(
        value,
      )
    );
  }
  function supported(filename) {
    return /\.(glb|obj|3mf|stl|step|stp)$/i.test(filename);
  }
  function statusLabel(item) {
    if (!item.owned) return "";
    const status = item.status || item.version?.status;
    const labels = [];
    if (item.withdrawn || status === "withdrawn") labels.push("已撤回");
    else if (status === "draft") labels.push("草稿");
    else if (status === "published") labels.push("已发布");
    if (item.visibility === "private") labels.push("私有");
    return labels.join(" · ");
  }
  function accessibleVersions(detail) {
    return detail.versions.filter(
      (x) => detail.owned || x.status === "published" || x.id === detail.version.id,
    );
  }
  class GeometryTransfer {
    begin(key, epoch, total) {
      this.reset();
      if (!Number.isSafeInteger(total) || total < 20 || total > 67108864)
        return false;
      this.key = key;
      this.epoch = epoch;
      this.bytes = new Uint8Array(total);
      this.offset = 0;
      return true;
    }
    append(key, epoch, offset, encoded) {
      if (!this.bytes || key !== this.key || epoch !== this.epoch) return false;
      if (
        offset !== this.offset ||
        typeof encoded !== "string" ||
        encoded.length > 262144
      ) {
        this.reset();
        return false;
      }
      let raw;
      try {
        raw = atob(encoded);
      } catch {
        this.reset();
        return false;
      }
      if (raw.length > this.bytes.length - this.offset) {
        this.reset();
        return false;
      }
      for (let i = 0; i < raw.length; i++)
        this.bytes[this.offset++] = raw.charCodeAt(i);
      return true;
    }
    finish(key, epoch) {
      if (
        !this.bytes ||
        key !== this.key ||
        epoch !== this.epoch ||
        this.offset !== this.bytes.length
      )
        return null;
      const bytes = this.bytes;
      this.reset();
      return bytes.buffer;
    }
    reset() {
      this.bytes = null;
      this.key = "";
      this.epoch = 0;
      this.offset = 0;
    }
  }
  class FrameUpdates {
    constructor(post, commit) {
      this.post = post;
      this.commit = commit;
      this.pending = false;
      this.depth = 0;
      this.dirty = false;
      this.disposed = false;
    }
    request() {
      if (this.disposed) return;
      this.dirty = true;
      if (this.depth || this.pending) return;
      this.pending = true;
      try {
        this.post(() => {
          this.pending = false;
          if (this.disposed || !this.dirty) return;
          this.dirty = false;
          this.commit();
          if (this.dirty) this.request();
        });
      } catch (error) {
        this.pending = false;
        throw error;
      }
    }
    batch(apply) {
      ++this.depth;
      try { apply(); }
      finally { --this.depth; if (this.dirty) this.request(); }
    }
    dispose() { this.disposed = true; this.commit = () => {}; }
  }
  const api = {
    FrameUpdates,
    project,
    safeImage,
    supported,
    statusLabel,
    accessibleVersions,
    GeometryTransfer,
  };
  if (typeof module === "object" && module.exports) module.exports = api;
  else root.libraryState = api;
})(typeof window === "object" ? window : globalThis);
