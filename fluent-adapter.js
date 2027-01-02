/* FluentHTML adapter for the existing Re:PhiEdit DOM.
   It decorates native controls with FluentHTML classes while preserving
   the editor's existing event handlers and native form semantics.
*/
(() => {
  "use strict";

  const textInputs = 'input:not([type="checkbox"]):not([type="radio"]):not([type="range"]):not([type="file"])';

  function decorate(element) {
    if (!(element instanceof Element)) return;

    if (element.matches("button")) {
      element.classList.add("fluent-Button");
      if (element.classList.contains("primary")) element.classList.add("fluent-PrimaryButton");
      if (element.hasAttribute("data-icon")) element.classList.add("fluent-ToolButton");
    }

    if (element.matches(textInputs)) element.classList.add("ez-fluent-textbox");
    if (element.matches("textarea")) element.classList.add("fluent-TextArea");
    if (element.matches("select")) element.classList.add("ez-fluent-select");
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
