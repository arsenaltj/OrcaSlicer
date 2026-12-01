import MarkdownIt from "markdown-it";

const markdown = new MarkdownIt({ html: false, linkify: false });
const mediaUrl = /^media:\/\/([a-f0-9-]{36})$/;
const safeImage = /^data:image\/(png|jpeg|webp);base64,[A-Za-z0-9+/=]+$/;
markdown.validateLink = (url) => /^https:\/\//i.test(url) || mediaUrl.test(url);

markdown.renderer.rules.image = (tokens, index, _options, env) => {
  const token = tokens[index];
  const alt = markdown.utils.escapeHtml(token.content);
  const id = mediaUrl.exec(token.attrGet("src") || "")?.[1];
  const src = env.gallery?.get(id);
  return src && safeImage.test(src) ? '<img src="' + src + '" alt="' + alt + '" loading="lazy">' : alt;
};
markdown.renderer.rules.link_open = (tokens, index, options, env, renderer) => {
  const token = tokens[index];
  if (!/^https:\/\//i.test(token.attrGet("href") || "")) token.attrSet("href", "#");
  token.attrSet("target", "_blank");
  token.attrSet("rel", "noopener noreferrer");
  return renderer.renderToken(tokens, index, options);
};

window.libraryDescription = {
  render(container, text, gallery) {
    container.classList.add("library-markdown");
    container.innerHTML = markdown.render(typeof text === "string" ? text : "", { gallery });
  },
};
