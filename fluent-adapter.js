/* FluentWeb compatibility bridge for the existing Re:PhiEdit DOM.
   Apply FluentWeb's native control classes to controls created by the editor
   and by dynamically rendered panels without altering their event handlers.
*/
(() => {
  "use strict";

  function decorate(element) {
    if (!(element instanceof Element)) return;
    if (element.matches("button")) {
      element.classList.add("f-btn");
      if (element.classList.contains("primary")) element.classList.add("f-btn--primary");
      if (element.hasAttribute("data-icon")) element.classList.add("f-btn--tool");
    }

    if (element.matches('input:not([type="checkbox"]):not([type="radio"]):not([type="range"]):not([type="file"]), select, textarea')) {
      element.classList.add("f-lineedit");
    }

    if (element.matches('input[type="range"]')) element.classList.add("ez-fluent-range");
  }

  function decorateTree(root) {
    if (!(root instanceof Element) && root !== document) return;
    if (root instanceof Element) decorate(root);
    root.querySelectorAll?.("button, input, select, textarea").forEach(decorate);
  }

  decorateTree(document);
  const observer = new MutationObserver(records => {
    for (const record of records) {
      for (const node of record.addedNodes) decorateTree(node);
    }
  });
  observer.observe(document.body, { childList: true, subtree: true });
})();
