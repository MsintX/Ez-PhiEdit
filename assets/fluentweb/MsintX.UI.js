(() => {
    "use strict";

    if (window.MsintXUI) return;

    const $ = (selector, root = document) => root.querySelector(selector);
    const $$ = (selector, root = document) => Array.from(root.querySelectorAll(selector));
    const make = (tag, className, text) => {
        const node = document.createElement(tag);
        if (className) node.className = className;
        if (text !== undefined) node.textContent = text;
        return node;
    };
    const emit = (element, name, detail = {}) => element.dispatchEvent(
        new CustomEvent(name, { bubbles: true, detail })
    );
    const clamp = (value, min, max) => Math.min(max, Math.max(min, value));
    const escape = value => String(value).replace(/[&<>"']/g, c => ({
        "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
    }[c]));
    const isElement = value => value instanceof Element;
    const isDisabled = element => element.matches(":disabled,[aria-disabled='true'],[data-disabled='true']");
    const radioGroup = element => {
        const name = element.dataset.group || element.getAttribute("name") || "";
        if (!name) return [element];
        const root = element.parentElement || document;
        return $$(".fluent-RadioButton", root).filter(item => (item.dataset.group || item.getAttribute("name") || "") === name);
    };
    const focusable = root => $$("button:not(:disabled),[href],input:not(:disabled),select:not(:disabled),textarea:not(:disabled),[tabindex]:not([tabindex='-1'])", root);

    const OK = Object.freeze([{ text: "确定", value: "OK", primary: true }]);
    const OKCancel = Object.freeze([
        { text: "确定", value: "OK", primary: true },
        { text: "取消", value: "Cancel" }
    ]);
    const YesNo = Object.freeze([
        { text: "是", value: "Yes", primary: true },
        { text: "否", value: "No" }
    ]);
    const YesNoCancel = Object.freeze([
        { text: "是", value: "Yes", primary: true },
        { text: "否", value: "No" },
        { text: "取消", value: "Cancel" }
    ]);

    const state = {
        dialog: null,
        flyout: null,
        menu: null,
        tip: null,
        calendar: null,
        observer: null,
        initialized: false,
        ids: 0
    };

    function normalizeButtons(buttons) {
        if (!Array.isArray(buttons)) return OK;
        return buttons.map((item, index) => typeof item === "string"
            ? { text: item, value: item, primary: index === 0 }
            : { text: String(item.text ?? item.label ?? item.value ?? ""), value: item.value ?? item.text, primary: !!item.primary, disabled: !!item.disabled, onClick: typeof item.onClick === "function" ? item.onClick : null });
    }

    const ContentDialog = Object.freeze({
        Show(content, title = "", buttons = OK) {
            if (state.dialog) return Promise.resolve(null);
            return new Promise(resolve => {
                const previousFocus = document.activeElement;
                const mask = make("div", "fluent-DialogMask");
                mask.dataset.contentDialog = "";
                const dialog = make("div", "fluent-Dialog");
                dialog.setAttribute("role", "dialog");
                dialog.setAttribute("aria-modal", "true");
                const body = make("div", "fluent-Dialog__body");
                const heading = make("div", "fluent-Dialog__title", title);
                heading.id = "fluent-dialog-title-" + (++state.ids);
                dialog.setAttribute("aria-labelledby", heading.id);
                const message = make("div", "fluent-Dialog__content");
                if (content instanceof Node) message.append(content);
                else message.textContent = content == null ? "" : String(content);
                const group = make("div", "fluent-Dialog__buttons");
                body.append(heading, message);
                let closed = false;
                const finish = result => {
                    if (closed) return;
                    closed = true;
                    mask.classList.remove("fluent-DialogMask--enter");
                    mask.classList.add("fluent-DialogMask--leave");
                    dialog.classList.remove("fluent-Dialog--enter");
                    dialog.classList.add("fluent-Dialog--leave");
                    document.removeEventListener("keydown", onKey);
                    window.setTimeout(() => {
                        mask.remove();
                        if (state.dialog === mask) {
                            state.dialog = null;
                            state.dialogFinish = null;
                        }
                        if (previousFocus && previousFocus.isConnected && previousFocus.focus) previousFocus.focus();
                        resolve(result);
                    }, 110);
                };
                const onKey = event => {
                    if (event.key === "Escape") {
                        event.preventDefault();
                        finish(null);
                    } else if (event.key === "Tab") {
                        const items = focusable(dialog);
                        if (!items.length) return;
                        const first = items[0], last = items[items.length - 1];
                        if (event.shiftKey && document.activeElement === first) {
                            event.preventDefault(); last.focus();
                        } else if (!event.shiftKey && document.activeElement === last) {
                            event.preventDefault(); first.focus();
                        }
                    }
                };
                for (const item of normalizeButtons(buttons)) {
                    const button = make("button", item.primary ? "fluent-Button fluent-PrimaryButton" : "fluent-Button", item.text);
                    button.type = "button";
                    button.disabled = item.disabled;
                    button.addEventListener("click", () => {
                        if (item.onClick) {
                            item.onClick();
                            return;
                        }
                        finish(item.value);
                    });
                    group.append(button);
                }
                dialog.append(body, group);
                mask.append(dialog);
                mask.addEventListener("click", event => {
                    if (event.target === mask) finish(null);
                });
                document.addEventListener("keydown", onKey);
                (document.body || document.documentElement).append(mask);
                state.dialog = mask;
                state.dialogFinish = finish;
                requestAnimationFrame(() => {
                    if (!mask.isConnected || closed) return;
                    mask.classList.add("fluent-DialogMask--enter");
                    dialog.classList.add("fluent-Dialog--enter");
                    $("button:not(:disabled)", group)?.focus();
                });
            });
        },
        Close(result = null) {
            if (!state.dialog || !state.dialogFinish) return false;
            state.dialogFinish(result);
            return true;
        }
    });

    function closeFloating(which, restoreFocus = false) {
        const current = state[which];
        if (!current) return;
        const anchor = current._anchor;
        current.remove();
        state[which] = null;
        if (anchor) {
            anchor.setAttribute("aria-expanded", "false");
            if (anchor.getAttribute("aria-controls") === current.id) anchor.removeAttribute("aria-controls");
            if (restoreFocus && anchor.isConnected) anchor.focus();
        }
    }

    function positionPopup(popup, anchor, preferred = "bottom") {
        const rect = anchor.getBoundingClientRect();
        if (popup.classList.contains("fluent-MenuFlyout")) {
            popup.style.minWidth = rect.width + "px";
            popup.style.maxWidth = "calc(100vw - 8px)";
        }
        const width = popup.offsetWidth || 240;
        const height = popup.offsetHeight || 120;
        const gap = 4;
        const below = rect.bottom + height + gap <= innerHeight;
        const above = rect.top - height - gap >= 0;
        const useAbove = preferred === "top" ? above || !below : !below && above;
        popup.style.position = "fixed";
        popup.style.left = clamp(rect.left, 4, Math.max(4, innerWidth - width - 4)) + "px";
        popup.style.top = (useAbove ? Math.max(4, rect.top - height - gap) : Math.min(innerHeight - height - 4, rect.bottom + gap)) + "px";
        popup.dataset.placement = useAbove ? "top" : "bottom";
    }

    function positionComboPopup(menu, combo, selectedItem) {
        const rect = combo.getBoundingClientRect();
        menu.style.position = "fixed";
        menu.style.minWidth = rect.width + "px";
        menu.style.maxWidth = "calc(100vw - 8px)";
        const width = menu.offsetWidth || rect.width;
        const height = menu.offsetHeight || 120;
        const viewportPadding = 4;
        const selectedCenter = selectedItem
            ? selectedItem.offsetTop + selectedItem.offsetHeight / 2
            : 0;

        // If the list is taller than its maximum visible height, keep the
        // selected option in view and align it with the ComboBox center.
        if (selectedItem && menu.scrollHeight > menu.clientHeight) {
            menu.scrollTop = Math.max(0, selectedCenter - menu.clientHeight / 2);
        }

        const visibleSelectedCenter = selectedItem
            ? selectedItem.offsetTop - menu.scrollTop + selectedItem.offsetHeight / 2
            : 0;
        const targetTop = rect.top + rect.height / 2 - visibleSelectedCenter;
        const top = clamp(
            targetTop,
            viewportPadding,
            Math.max(viewportPadding, innerHeight - height - viewportPadding)
        );

        menu.style.left = clamp(rect.left, viewportPadding, Math.max(viewportPadding, innerWidth - width - viewportPadding)) + "px";
        menu.style.top = top + "px";
        menu.dataset.comboMenu = "true";
        menu.style.setProperty("--combo-origin-y", visibleSelectedCenter + "px");
    }

    const Flyout = Object.freeze({
        Show(anchor, content, options = {}) {
            if (!isElement(anchor)) throw new TypeError("Flyout.Show requires an anchor element.");
            closeFloating("flyout");
            closeFloating("menu");
            const node = make("div", "fluent-Flyout" + (options.className ? " " + options.className : ""));
            node.id = "fluent-flyout-" + (++state.ids);
            node.setAttribute("role", "dialog");
            if (options.title) {
                const title = make("div", "fluent-Flyout__title", options.title);
                title.id = node.id + "-title";
                node.setAttribute("aria-labelledby", title.id);
                node.append(title);
            }
            const body = make("div", "fluent-Flyout__content");
            if (content instanceof Node) body.append(content);
            else if (typeof content === "string" && options.html === true) body.innerHTML = content;
            else body.textContent = content == null ? "" : String(content);
            node.append(body);
            (document.body || document.documentElement).append(node);
            state.flyout = node;
            node._anchor = anchor;
            anchor.setAttribute("aria-haspopup", "dialog");
            anchor.setAttribute("aria-controls", node.id);
            anchor.setAttribute("aria-expanded", "true");
            positionPopup(node, anchor, options.placement || "bottom");
            requestAnimationFrame(() => node.dataset.show = "true");
            return node;
        },
        Close() { closeFloating("flyout", true); }
    });

    const TeachingTip = Object.freeze({
        Show(anchor, title, content, options = {}) {
            if (!isElement(anchor)) throw new TypeError("TeachingTip.Show requires an anchor element.");
            closeFloating("tip");
            const node = make("div", "fluent-TeachingTip");
            node.id = "fluent-teachingtip-" + (++state.ids);
            node.setAttribute("role", "dialog");
            const tipTitle = make("div", "fluent-TeachingTip__title", title ?? "");
            tipTitle.id = node.id + "-title";
            node.setAttribute("aria-labelledby", tipTitle.id);
            node.append(tipTitle);
            node.append(make("div", "fluent-TeachingTip__content", content ?? ""));
            const actions = make("div", "fluent-TeachingTip__actions");
            const close = make("button", "fluent-Button fluent-PrimaryButton", options.buttonText || "知道了");
            close.type = "button";
            close.addEventListener("click", () => closeFloating("tip", true));
            actions.append(close);
            if (options.dismissText) {
                const dismiss = make("button", "fluent-Button", options.dismissText);
                dismiss.type = "button";
                dismiss.addEventListener("click", () => closeFloating("tip", true));
                actions.append(dismiss);
            }
            node.append(actions);
            (document.body || document.documentElement).append(node);
            state.tip = node;
            node._anchor = anchor;
            anchor.setAttribute("aria-haspopup", "dialog");
            anchor.setAttribute("aria-controls", node.id);
            anchor.setAttribute("aria-expanded", "true");
            positionPopup(node, anchor, options.placement || "bottom");
            requestAnimationFrame(() => node.dataset.show = "true");
            return node;
        },
        Close() { closeFloating("tip", true); }
    });

    const MenuFlyout = Object.freeze({
        Show(anchor, items = [], options = {}) {
            if (!isElement(anchor)) throw new TypeError("MenuFlyout.Show requires an anchor element.");
            closeFloating("menu");
            const menu = make("div", "fluent-MenuFlyout");
            menu.id = "fluent-menu-" + (++state.ids);
            menu.setAttribute("role", "menu");
            for (const item of items) {
                if (item === null || item.separator) {
                    const separator = make("div", "fluent-MenuFlyout__separator");
                    separator.setAttribute("role", "separator");
                    menu.append(separator);
                    continue;
                }
                const button = make("button", "fluent-MenuFlyout__item", item.text ?? item.label ?? "");
                button.type = "button";
                button.setAttribute("role", "menuitem");
                button.disabled = !!item.disabled;
                if (item.checked) button.dataset.checked = "true";
                if (item.icon instanceof Node) button.prepend(item.icon);
                button.addEventListener("click", () => {
                    closeFloating("menu", true);
                    if (typeof item.onClick === "function") item.onClick(item);
                    emit(anchor, "fluent-select", { item });
                });
                menu.append(button);
            }
            (document.body || document.documentElement).append(menu);
            state.menu = menu;
            menu._anchor = anchor;
            anchor.setAttribute("aria-haspopup", "menu");
            anchor.setAttribute("aria-controls", menu.id);
            anchor.setAttribute("aria-expanded", "true");
            positionPopup(menu, anchor, options.placement || "bottom");
            requestAnimationFrame(() => menu.dataset.show = "true");
            focusable(menu)[0]?.focus();
            return menu;
        },
        Close() { closeFloating("menu", true); }
    });

    const InfoBar = Object.freeze({
        Show(message, type = "info", options = {}) {
            const bar = make("div", "fluent-InfoBar fluent-InfoBar--enter");
            bar.dataset.type = type;
            bar.setAttribute("role", type === "error" ? "alert" : "status");
            bar.setAttribute("aria-live", type === "error" ? "assertive" : "polite");
            if (options.title) bar.append(make("b", "fluent-InfoBar__title", options.title));
            bar.append(make("span", "fluent-InfoBar__content", message ?? ""));
            const close = make("button", "fluent-InfoBar__close", "×");
            close.type = "button";
            close.setAttribute("aria-label", options.closeLabel || "关闭");
            bar.append(close);
            (options.parent || document.body || document.documentElement).append(bar);
            if (Number(options.duration) > 0) window.setTimeout(() => {
                if (!bar.isConnected) return;
                bar.classList.add("fluent-InfoBar--leave");
                window.setTimeout(() => bar.remove(), 220);
            }, Number(options.duration));
            return bar;
        }
    });

    function wireToolTip(anchor) {
        if (!isElement(anchor) || anchor._fluentToolTipBound) return;
        let tip = $(".fluent-ToolTip", anchor);
        if (!tip) {
            tip = make("span", "fluent-ToolTip", anchor.dataset.tooltip || "");
            anchor.append(tip);
        }
        if (!tip.id) tip.id = "fluent-tooltip-" + (++state.ids);
        anchor.setAttribute("aria-describedby", tip.id);
        anchor._fluentToolTipBound = true;
        let timer = 0;
        const show = () => {
            window.clearTimeout(timer);
            timer = window.setTimeout(() => {
                anchor.dataset.tipShow = "true";
                anchor.classList.add("is-hover");
            }, 300);
        };
        const hide = () => {
            window.clearTimeout(timer);
            anchor.dataset.tipShow = "false";
            anchor.classList.remove("is-hover");
        };
        anchor.addEventListener("mouseenter", show);
        anchor.addEventListener("mouseleave", hide);
        anchor.addEventListener("focusin", show);
        anchor.addEventListener("focusout", hide);
    }

    const ToolTip = Object.freeze({
        Attach(element, text) {
            if (!isElement(element)) throw new TypeError("ToolTip.Attach requires an element.");
            element.classList.add("fluent-ToolTip-anchor");
            element.dataset.tooltip = String(text ?? "");
            const tip = $(".fluent-ToolTip", element);
            if (tip) tip.textContent = element.dataset.tooltip;
            wireToolTip(element);
            return element;
        }
    });


    const collect = (root, selector) => {
        const result = [];
        if (root instanceof Element && root.matches(selector)) result.push(root);
        if (root && root.querySelectorAll) result.push(...$$(selector, root));
        return result;
    };

    function ensureButtonInheritance(root) {
        if (root.matches?.(".fluent-PrimaryButton")) root.classList.add("fluent-Button");
        $$(".fluent-PrimaryButton", root).forEach(element => element.classList.add("fluent-Button"));
    }

    function ensureTextBox(root) {
        const inputs = [];
        if (root.matches?.(".fluent-TextBox")) inputs.push(root);
        inputs.push(...$$(".fluent-TextBox", root));
        for (const input of inputs) {
            if (input.parentElement?.classList.contains("fluent-TextBox-wrap") || input.classList.contains("fluent-ComboBox__input") || input.closest(".fluent-SpinBox")) continue;
            if (!input.parentNode) continue;
            const wrapper = make("div", "fluent-TextBox-wrap");
            input.parentNode.insertBefore(wrapper, input);
            wrapper.append(input);
        }
    }

    function updateProgressRing(arc, value) {
        const radius = Number(arc.getAttribute("r"));
        if (!Number.isFinite(radius) || radius <= 0) return;
        const number = clamp(Number(value) || 0, 0, 100);
        const circumference = 2 * Math.PI * radius;
        arc.style.strokeDasharray = (circumference * number / 100) + " " + circumference;
    }

    function initProgress(root) {
        const bars = collect(root, ".fluent-ProgressBar");
        for (const bar of bars) {
            const value = Number(bar.dataset.value);
            if (Number.isFinite(value)) {
                const number = clamp(value, 0, 100);
                const fill = $(".fluent-ProgressBar__bar", bar);
                if (fill) fill.style.width = number + "%";
                bar.setAttribute("role", "progressbar");
                bar.setAttribute("aria-valuemin", "0");
                bar.setAttribute("aria-valuemax", "100");
                bar.setAttribute("aria-valuenow", String(number));
            }
        }
        collect(root, ".fluent-ProgressRing__arc").forEach(arc => {
            if (arc.dataset.value !== undefined) {
                const number = clamp(Number(arc.dataset.value) || 0, 0, 100);
                updateProgressRing(arc, number);
                arc.setAttribute("role", "progressbar");
                arc.setAttribute("aria-valuemin", "0");
                arc.setAttribute("aria-valuemax", "100");
                arc.setAttribute("aria-valuenow", String(number));
            }
        });
    }

    function process(root) {
        if (!root || typeof root.querySelectorAll !== "function") return;
        ensureButtonInheritance(root);
        ensureTextBox(root);
        initProgress(root);
        collect(root, ".fluent-ToggleSwitch,.fluent-CheckBox,.fluent-RadioButton,.fluent-ToggleButton,.fluent-PillButton").forEach(control => {
            const checked = control.dataset.checked === "true";
            if (control.hasAttribute("data-checked")) {
                control.setAttribute("aria-checked", control.dataset.partial === "true" ? "mixed" : String(checked));
            }
            if (control.matches(".fluent-ToggleSwitch")) {
                control.setAttribute("role", "switch");
                if (!control.hasAttribute("tabindex")) control.tabIndex = 0;
            } else if (control.matches(".fluent-CheckBox")) {
                control.setAttribute("role", "checkbox");
                if (!control.hasAttribute("tabindex")) control.tabIndex = 0;
            } else if (control.matches(".fluent-RadioButton")) {
                control.setAttribute("role", "radio");
                control.tabIndex = checked ? 0 : -1;
                const groupName = control.dataset.group || control.getAttribute("name") || "";
                const group = control.parentElement;
                if (groupName && radioGroup(control).length > 1 && group && !group.hasAttribute("role")) group.setAttribute("role", "radiogroup");
            }
            if (control.matches(".fluent-ToggleButton,.fluent-PillButton")) control.setAttribute("aria-pressed", String(checked));
        });
        collect(root, ".fluent-ComboBox").forEach(combo => {
            combo.setAttribute("role", "combobox");
            combo.setAttribute("aria-haspopup", "listbox");
            if (!combo.hasAttribute("aria-expanded")) combo.setAttribute("aria-expanded", "false");
            const input = $(".fluent-ComboBox__input", combo);
            if (input) input.setAttribute("aria-autocomplete", "list");
            else if (!combo.hasAttribute("tabindex")) combo.tabIndex = 0;
        });
        collect(root, ".fluent-NavigationView").forEach(nav => {
            const item = $(".fluent-NavigationView__item[data-selected='true']", nav) || $$(".fluent-NavigationView__item", nav)[0];
            positionNavigationIndicator(nav, item);
        });
        collect(root, ".fluent-Pivot").forEach(pivot => {
            pivot.setAttribute("role", "tablist");
            const items = $$(".fluent-Pivot__item", pivot);
            if (items.length && !items.some(item => item.dataset.selected === "true")) items[0].dataset.selected = "true";
            items.forEach(item => {
                const selected = item.dataset.selected === "true";
                item.setAttribute("role", "tab");
                item.setAttribute("aria-selected", String(selected));
                item.tabIndex = selected ? 0 : -1;
            });
        });
        collect(root, ".fluent-SegmentedControl").forEach(control => {
            control.setAttribute("role", "radiogroup");
            const items = $$(".fluent-SegmentedControl__item", control);
            if (items.length && !items.some(item => item.dataset.selected === "true")) items[0].dataset.selected = "true";
            items.forEach(item => {
                const selected = item.dataset.selected === "true";
                item.setAttribute("role", "radio");
                item.setAttribute("aria-checked", String(selected));
                item.tabIndex = selected ? 0 : -1;
            });
        });
        collect(root, ".fluent-NavigationView").forEach(nav => {
            const item = $(".fluent-NavigationView__item[data-selected='true']", nav) || $$(".fluent-NavigationView__item", nav)[0];
            positionNavigationIndicator(nav, item);
        });
        collect(root, ".fluent-Pivot").forEach(pivot => {
            const item = $(".fluent-Pivot__item[data-selected='true']", pivot) || $$(".fluent-Pivot__item", pivot)[0];
            positionPivotIndicator(pivot, item);
        });
        collect(root, ".fluent-SegmentedControl").forEach(control => {
            const item = $(".fluent-SegmentedControl__item[data-selected='true']", control) || $$(".fluent-SegmentedControl__item", control)[0];
            positionSegmentedPill(control, item);
        });
        collect(root, ".fluent-NavigationView").forEach(nav => {
            nav.setAttribute("role", "navigation");
            const items = $$(".fluent-NavigationView__item", nav);
            if (items.length && !items.some(item => item.dataset.selected === "true")) items[0].dataset.selected = "true";
            items.forEach(item => {
                const selected = item.dataset.selected === "true";
                item.setAttribute("role", "link");
                item.setAttribute("aria-current", selected ? "page" : "false");
                item.tabIndex = selected ? 0 : -1;
            });
            const menuButton = $(".fluent-NavigationView__menu-btn", nav);
            if (menuButton) {
                menuButton.setAttribute("aria-label", nav.dataset.collapsed === "true" ? "展开导航" : "折叠导航");
                menuButton.setAttribute("aria-expanded", String(nav.dataset.collapsed !== "true"));
            }
            const fab = $(".fluent-NavigationView__fab", nav);
            if (fab) {
                fab.setAttribute("aria-label", "打开导航");
                fab.setAttribute("aria-expanded", String(nav.dataset.open === "true"));
            }
            const scrim = $(".fluent-NavigationView__scrim", nav);
            if (scrim) {
                scrim.setAttribute("role", "button");
                scrim.setAttribute("tabindex", "0");
                scrim.setAttribute("aria-label", "关闭导航");
            }
        });
        collect(root, ".fluent-Breadcrumb").forEach(breadcrumb => {
            breadcrumb.setAttribute("role", "navigation");
            if (!breadcrumb.hasAttribute("aria-label")) breadcrumb.setAttribute("aria-label", "Breadcrumb");
            $$(".fluent-Breadcrumb__item", breadcrumb).forEach(item => {
                item.setAttribute("role", "link");
                if (!item.hasAttribute("tabindex")) item.tabIndex = 0;
                if (item.dataset.last === "true") item.setAttribute("aria-current", "page");
            });
        });
        collect(root, ".fluent-TabView").forEach(view => {
            const tabs = $$(".fluent-TabView__tab", view);
            const panels = $$(".fluent-TabView__body,[data-tab-panel]", view);
            $(".fluent-TabView__tabs", view)?.setAttribute("role", "tablist");
            tabs.forEach((tab, index) => {
                const selected = tab.dataset.active === "true";
                tab.setAttribute("role", "tab");
                tab.setAttribute("aria-selected", String(selected));
                tab.tabIndex = selected ? 0 : -1;
                if (panels[index]) {
                    if (!panels[index].id) panels[index].id = "fluent-tabpanel-" + (++state.ids);
                    tab.setAttribute("aria-controls", panels[index].id);
                    panels[index].setAttribute("role", "tabpanel");
                    panels[index].setAttribute("aria-labelledby", tab.id || (tab.id = "fluent-tab-" + (++state.ids)));
                }
            });
        });
        collect(root, ".fluent-InfoBar").forEach(bar => {
            const error = bar.dataset.type === "error";
            bar.setAttribute("role", error ? "alert" : "status");
            bar.setAttribute("aria-live", error ? "assertive" : "polite");
        });
        collect(root, ".fluent-Card--clickable").forEach(card => {
            card.setAttribute("role", "button");
            if (!card.hasAttribute("tabindex")) card.tabIndex = 0;
        });
        collect(root, ".fluent-TreeView").forEach(tree => {
            tree.setAttribute("role", "tree");
            const items = $$(".fluent-TreeView__item", tree);
            const selectedExists = items.some(item => item.dataset.selected === "true");
            items.forEach((item, index) => {
                item.setAttribute("role", "treeitem");
                const selected = item.dataset.selected === "true";
                item.setAttribute("aria-selected", String(selected));
                item.tabIndex = selected || (!selectedExists && index === 0) ? 0 : -1;
                const caret = $(".fluent-TreeView__caret", item);
                const group = item.nextElementSibling;
                if (caret && group && group.matches("[role='group'],.fluent-TreeView__children,.dx-tree-children")) {
                    group.setAttribute("role", "group");
                    item.setAttribute("aria-expanded", String(!group.hidden));
                }
            });
        });
    }

    function positionNavigationIndicator(root, item) {
        const indicator = $(".fluent-NavigationView__indicator", root);
        if (!indicator || !item) return;
        indicator.style.transform = "translateY(" + (item.offsetTop + (item.offsetHeight - 16) / 2) + "px)";
    }

    function positionPivotIndicator(root, item) {
        const indicator = $(".fluent-Pivot__indicator", root);
        if (!indicator || !item) return;
        indicator.style.width = "16px";
        indicator.style.transform = "translateX(" + (item.offsetLeft + item.offsetWidth / 2 - 8) + "px)";
    }

    function positionSegmentedPill(root, item) {
        const pill = $(".fluent-SegmentedControl__pill", root);
        if (!pill || !item) return;
        pill.style.width = item.offsetWidth + "px";
        pill.style.transform = "translateX(" + item.offsetLeft + "px)";
    }

    function toggleState(element, checked) {
        element.dataset.checked = String(checked);
        if (element.matches(".fluent-CheckBox")) element.dataset.partial = "false";
        element.setAttribute("aria-checked", String(checked));
        if (element.matches("button,.fluent-ToggleButton,.fluent-PillButton")) element.setAttribute("aria-pressed", String(checked));
        emit(element, "fluent-change", { checked });
        emit(element, "change", { checked });
    }

    function openCombo(combo) {
        closeFloating("menu");
        const input = $(".fluent-ComboBox__input", combo);
        const items = (combo.dataset.items || "").split("|").filter(Boolean);
        const menu = make("div", "fluent-MenuFlyout");
        menu.id = "fluent-combo-menu-" + (++state.ids);
        menu.setAttribute("role", "listbox");
        combo.setAttribute("aria-controls", menu.id);
        items.forEach((value, index) => {
            const selected = index === Number(combo.dataset.selectedIndex || 0);
            const item = make("div", "fluent-MenuFlyout__item", value);
            item.setAttribute("role", "option");
            item.setAttribute("aria-selected", String(selected));
            item.dataset.selected = String(selected);
            item.tabIndex = -1;
            item.addEventListener("click", () => {
                if (input) input.value = value;
                else {
                    const label = Array.from(combo.children).find(child => !child.classList.contains("fluent-ComboBox__chevron"));
                    if (label) label.textContent = value;
                }
                combo.dataset.selectedIndex = String(index);
                menu.querySelectorAll(".fluent-MenuFlyout__item").forEach((option, optionIndex) => {
                    const isSelected = optionIndex === index;
                    option.dataset.selected = String(isSelected);
                    option.setAttribute("aria-selected", String(isSelected));
                });
                closeFloating("menu", true);
                if (input && input.isConnected) input.focus();
                emit(combo, "change", { value, index });
            });
            menu.append(item);
        });
        (document.body || document.documentElement).append(menu);
        state.menu = menu;
        menu._anchor = combo;
        combo.setAttribute("aria-expanded", "true");
        positionPopup(menu, combo, "bottom");
        const selectedItem = menu.children[Number(combo.dataset.selectedIndex || 0)] || menu.firstElementChild;
        selectedItem?.focus({ preventScroll: true });
        positionComboPopup(menu, combo, selectedItem);
        requestAnimationFrame(() => menu.dataset.show = "true");
    }

    function closeCalendar(restoreFocus = false) {
        const popup = state.calendar;
        if (!popup) return;
        const anchor = popup._anchor;
        popup.remove();
        if (anchor) {
            anchor.dataset.open = "false";
            anchor.setAttribute("aria-expanded", "false");
            if (anchor.getAttribute("aria-controls") === popup.id) anchor.removeAttribute("aria-controls");
            if (restoreFocus && anchor.isConnected) anchor.focus();
        }
        if (popup._wrapper) popup._wrapper.dataset.open = "false";
        state.calendar = null;
    }

    function formatDate(date) {
        return date.getFullYear() + "-" + String(date.getMonth() + 1).padStart(2, "0") + "-" + String(date.getDate()).padStart(2, "0");
    }

    function showCalendar(field) {
        closeCalendar();
        const wrapper = field.closest(".fluent-CalendarDatePicker");
        if (!wrapper) return;
        const parsedDate = wrapper.dataset.date ? new Date(wrapper.dataset.date + "T00:00:00") : new Date();
        const initial = Number.isNaN(parsedDate.getTime()) ? new Date() : parsedDate;
        let view = new Date(initial.getFullYear(), initial.getMonth(), 1);
        const popup = make("div", "fluent-CalendarDatePicker__popup");
        popup.id = "fluent-calendar-" + (++state.ids);
        popup.setAttribute("role", "dialog");
        popup.setAttribute("aria-label", "选择日期");
        state.calendar = popup;
        popup._anchor = field;
        popup._wrapper = wrapper;
        wrapper.dataset.open = "true";
        field.dataset.open = "true";
        field.setAttribute("aria-haspopup", "dialog");
        field.setAttribute("aria-controls", popup.id);
        field.setAttribute("aria-expanded", "true");

        function render() {
            popup.replaceChildren();
            const header = make("div", "fluent-CalendarDatePicker__header");
            const prev = make("button", "fluent-CalendarDatePicker__nav", "‹");
            const next = make("button", "fluent-CalendarDatePicker__nav", "›");
            const title = make("span", "fluent-CalendarDatePicker__title", view.getFullYear() + " 年 " + (view.getMonth() + 1) + " 月");
            prev.type = next.type = "button";
            prev.addEventListener("click", () => { view.setMonth(view.getMonth() - 1); render(); });
            next.addEventListener("click", () => { view.setMonth(view.getMonth() + 1); render(); });
            header.append(prev, title, next);
            const week = make("div", "fluent-CalendarDatePicker__week");
            ["日", "一", "二", "三", "四", "五", "六"].forEach(day => week.append(make("span", "", day)));
            const grid = make("div", "fluent-CalendarDatePicker__grid");
            const offset = new Date(view.getFullYear(), view.getMonth(), 1).getDay();
            const count = new Date(view.getFullYear(), view.getMonth() + 1, 0).getDate();
            for (let i = 0; i < offset; i++) grid.append(make("span", ""));
            for (let day = 1; day <= count; day++) {
                const button = make("button", "fluent-CalendarDatePicker__day", String(day));
                button.type = "button";
                const date = new Date(view.getFullYear(), view.getMonth(), day);
                button.dataset.selected = String(formatDate(date) === formatDate(initial));
                button.addEventListener("click", () => {
                    wrapper.dataset.date = formatDate(date);
                    const label = $(".fluent-CalendarDatePicker__text", wrapper);
                    if (label) label.textContent = formatDate(date);
                    emit(wrapper, "change", { value: date, text: formatDate(date) });
                    closeCalendar(true);
                });
                grid.append(button);
            }
            popup.append(header, week, grid);
            positionPopup(popup, field, "bottom");
        }
        (document.body || document.documentElement).append(popup);
        render();
    }

    function activateTab(tab, notify = true) {
        const root = tab.closest(".fluent-TabView");
        if (!root) return;
        const tabs = $$(".fluent-TabView__tab", root);
        const index = tabs.indexOf(tab);
        tabs.forEach((item, i) => {
            item.dataset.active = String(i === index);
            item.setAttribute("role", "tab");
            item.setAttribute("aria-selected", String(i === index));
            item.tabIndex = i === index ? 0 : -1;
        });
        const panels = $$(".fluent-TabView__body,[data-tab-panel]", root);
        panels.forEach((panel, i) => panel.hidden = i !== index);
        if (notify) emit(root, "change", { index, tab });
    }

    function selectNavigation(item) {
        const root = item.closest(".fluent-NavigationView");
        if (!root) return;
        $$(".fluent-NavigationView__item", root).forEach(node => {
            const selected = node === item;
            node.dataset.selected = String(selected);
            node.setAttribute("aria-current", selected ? "page" : "false");
            node.tabIndex = selected ? 0 : -1;
        });
        positionNavigationIndicator(root, item);
        if (root.dataset.narrow === "true") {
            root.dataset.open = "false";
            const fab = $(".fluent-NavigationView__fab", root);
            if (fab) {
                fab.setAttribute("aria-expanded", "false");
                fab.focus();
            }
        }
        emit(root, "navigate", { item, value: item.dataset.value || item.textContent.trim() });
    }

    function activateFlip(container, index) {
        const stage = $(".fluent-FlipView__stage", container);
        const dots = $$(".fluent-FlipView__dot", container);
        const items = container._fluentItems || [];
        if (!stage || !items.length) return;
        const next = (index + items.length) % items.length;
        container.dataset.index = String(next);
        stage.replaceChildren();
        const item = items[next];
        if (item instanceof Node) stage.append(item.cloneNode(true));
        else if (typeof item === "string") stage.textContent = item;
        else if (item && item.nodeType) stage.append(item);
        dots.forEach((dot, i) => dot.dataset.active = String(i === next));
        emit(container, "change", { index: next, item });
    }

    function onClick(event) {
        const target = event.target;
        if (!isElement(target)) return;

        const dialogClose = target.closest("[data-dialog-close]");
        if (dialogClose && state.dialogFinish) { state.dialogFinish(null); return; }

        const toggle = target.closest(".fluent-ToggleSwitch,.fluent-ToggleButton,.fluent-PillButton,[data-fluent-toggle]");
        if (toggle && !isDisabled(toggle)) {
            event.preventDefault();
            toggleState(toggle, toggle.dataset.checked !== "true");
            return;
        }

        const checkbox = target.closest(".fluent-CheckBox");
        if (checkbox && !isDisabled(checkbox)) {
            let next = checkbox.dataset.checked === "true" ? 1 : checkbox.dataset.partial === "true" ? 2 : 0;
            next = checkbox.hasAttribute("data-tristate") ? (next + 1) % 3 : (next === 1 ? 0 : 1);
            checkbox.dataset.checked = String(next === 1);
            checkbox.dataset.partial = String(next === 2);
            checkbox.setAttribute("aria-checked", next === 2 ? "mixed" : String(next === 1));
            const box = $(".fluent-CheckBox__box", checkbox);
            if (box) {
                if (next === 1) box.innerHTML = '<svg viewBox="0 0 13 13" width="13" height="13" aria-hidden="true"><path d="m2 6.5 3 3 6-6" fill="none" stroke="white" stroke-width="1.5"/></svg>';
                else if (next === 2) box.innerHTML = '<span class="fluent-CheckBox__dash" aria-hidden="true"></span>';
                else box.replaceChildren();
            }
            emit(checkbox, "fluent-change", { checked: next === 1, indeterminate: next === 2 });
            emit(checkbox, "change", { checked: next === 1, indeterminate: next === 2 });
            return;
        }

        const radio = target.closest(".fluent-RadioButton");
        if (radio && !isDisabled(radio)) {
            radioGroup(radio).forEach(item => {
                item.dataset.checked = String(item === radio);
                item.setAttribute("aria-checked", String(item === radio));
                item.tabIndex = item === radio ? 0 : -1;
            });
            emit(radio, "change", { checked: true, value: radio.dataset.value || radio.textContent.trim() });
            return;
        }

        const combo = target.closest(".fluent-ComboBox");
        if (combo && !target.closest("input")) {
            if (state.menu?._anchor === combo) closeFloating("menu");
            else openCombo(combo);
            return;
        }

        const dateField = target.closest(".fluent-CalendarDatePicker__field");
        if (dateField) {
            if (state.calendar?._anchor === dateField) closeCalendar();
            else showCalendar(dateField);
            return;
        }

        const spinButton = target.closest(".fluent-SpinBox__btn");
        if (spinButton) {
            const root = spinButton.closest(".fluent-SpinBox");
            const input = $("input", root);
            if (!input || input.disabled) return;
            const step = Number(input.step) || 1;
            const min = input.min === "" ? -Infinity : Number(input.min);
            const max = input.max === "" ? Infinity : Number(input.max);
            input.value = String(clamp((Number(input.value) || 0) + (Number(spinButton.dataset.value || spinButton.dataset.spin) || 0) * step, min, max));
            input.dispatchEvent(new Event("input", { bubbles: true }));
            input.dispatchEvent(new Event("change", { bubbles: true }));
            return;
        }

        const password = target.closest(".fluent-TextBox__toggle");
        if (password) {
            const wrapper = password.closest(".fluent-TextBox-wrap--password");
            const input = $("input", wrapper);
            if (input) {
                input.type = input.type === "password" ? "text" : "password";
                password.setAttribute("aria-label", input.type === "password" ? "显示密码" : "隐藏密码");
            }
            return;
        }

        const pivotItem = target.closest(".fluent-Pivot__item");
        if (pivotItem && !isDisabled(pivotItem)) {
            const root = pivotItem.closest(".fluent-Pivot");
            if (!root) return;
            $$(".fluent-Pivot__item", root).forEach(item => {
                const selected = item === pivotItem;
                item.dataset.selected = String(selected);
                item.setAttribute("aria-selected", String(selected));
                item.tabIndex = selected ? 0 : -1;
            });
            positionPivotIndicator(root, pivotItem);
            emit(root, "change", { value: pivotItem.dataset.value || pivotItem.textContent.trim(), item: pivotItem });
            return;
        }

        const segment = target.closest(".fluent-SegmentedControl__item");
        if (segment && !isDisabled(segment)) {
            const root = segment.closest(".fluent-SegmentedControl");
            if (!root) return;
            const items = $$(".fluent-SegmentedControl__item", root);
            items.forEach(item => {
                const selected = item === segment;
                item.dataset.selected = String(selected);
                item.setAttribute("aria-checked", String(selected));
                item.tabIndex = selected ? 0 : -1;
            });
            positionSegmentedPill(root, segment);
            emit(root, "change", { index: items.indexOf(segment), value: segment.dataset.value || segment.textContent.trim() });
            return;
        }

        const tab = target.closest(".fluent-TabView__tab");
        if (tab) { activateTab(tab); return; }

        const breadcrumb = target.closest(".fluent-Breadcrumb__item");
        if (breadcrumb) {
            const root = breadcrumb.closest(".fluent-Breadcrumb");
            if (!root) return;
            $$(".fluent-Breadcrumb__item", root).forEach(item => {
                item.dataset.last = String(item === breadcrumb);
                if (item === breadcrumb) item.setAttribute("aria-current", "page");
                else item.removeAttribute("aria-current");
            });
            emit(root, "navigate", { item: breadcrumb, index: $$(".fluent-Breadcrumb__item", root).indexOf(breadcrumb) });
            return;
        }

        const listItem = target.closest(".fluent-ListView__item");
        if (listItem) {
            const root = listItem.closest(".fluent-ListView");
            if (root && !isDisabled(listItem)) {
                const items = $$(".fluent-ListView__item", root);
                items.forEach(item => {
                    const selected = item === listItem;
                    item.dataset.selected = String(selected);
                    item.setAttribute("aria-selected", String(selected));
                    item.tabIndex = selected ? 0 : -1;
                });
                emit(root, "select", { item: listItem, index: items.indexOf(listItem), value: listItem.dataset.value || listItem.textContent.trim() });
            }
            return;
        }

        const treeItem = target.closest(".fluent-TreeView__item");
        if (treeItem && !isDisabled(treeItem)) {
            const caret = $(".fluent-TreeView__caret", treeItem);
            const childGroup = treeItem.nextElementSibling;
            if (caret && childGroup && (childGroup.matches("[role='group'],.fluent-TreeView__children,.dx-tree-children"))) {
                childGroup.hidden = !childGroup.hidden;
                caret.dataset.open = String(!childGroup.hidden);
                treeItem.setAttribute("aria-expanded", String(!childGroup.hidden));
            }
            const root = treeItem.closest(".fluent-TreeView");
            if (!root) return;
            $$(".fluent-TreeView__item", root).forEach(item => {
                const selected = item === treeItem;
                item.dataset.selected = String(selected);
                item.setAttribute("aria-selected", String(selected));
                item.tabIndex = selected ? 0 : -1;
            });
            emit(root, "select", { item: treeItem, value: treeItem.dataset.value || treeItem.textContent.trim() });
            return;
        }

        const flipNav = target.closest(".fluent-FlipView__nav,.fluent-FlipView__dot");
        if (flipNav) {
            const root = flipNav.closest(".fluent-FlipView");
            const current = Number(root.dataset.index || 0);
            if (flipNav.classList.contains("fluent-FlipView__dot")) activateFlip(root, Number(flipNav.dataset.index || Array.from(flipNav.parentElement.children).indexOf(flipNav)));
            else activateFlip(root, current + (flipNav.classList.contains("fluent-FlipView__nav--next") ? 1 : -1));
            return;
        }

        const navMenuButton = target.closest(".fluent-NavigationView__menu-btn");
        if (navMenuButton) {
            const root = navMenuButton.closest(".fluent-NavigationView");
            if (!root) return;
            root.dataset.collapsed = String(root.dataset.collapsed !== "true");
            navMenuButton.setAttribute("aria-expanded", String(root.dataset.collapsed !== "true"));
            navMenuButton.setAttribute("aria-label", root.dataset.collapsed === "true" ? "展开导航" : "折叠导航");
            emit(root, "toggle", { collapsed: root.dataset.collapsed === "true" });
            return;
        }
        const navFab = target.closest(".fluent-NavigationView__fab");
        if (navFab) {
            const root = navFab.closest(".fluent-NavigationView");
            if (!root) return;
            root.dataset.open = "true";
            navFab.setAttribute("aria-expanded", "true");
            emit(root, "open", { open: true });
            return;
        }
        const navScrim = target.closest(".fluent-NavigationView__scrim");
        if (navScrim) {
            const root = navScrim.closest(".fluent-NavigationView");
            if (!root) return;
            root.dataset.open = "false";
            $(".fluent-NavigationView__fab", root)?.setAttribute("aria-expanded", "false");
            emit(root, "close", { open: false });
            return;
        }
        const navItem = target.closest(".fluent-NavigationView__item");
        if (navItem) { selectNavigation(navItem); return; }

        const menuItem = target.closest(".fluent-MenuFlyout__item");
        if (menuItem && state.menu && state.menu.contains(menuItem)) return;

        const infoClose = target.closest(".fluent-InfoBar__close");
        if (infoClose) {
            const bar = infoClose.closest(".fluent-InfoBar");
            bar.classList.add("fluent-InfoBar--leave");
            window.setTimeout(() => bar.remove(), 220);
            return;
        }

        const dropdown = target.closest(".fluent-DropDownButton,.fluent-SplitButton-caret");
        if (dropdown) {
            const root = dropdown.closest(".fluent-DropDownButton,.fluent-SplitButton") || dropdown;
            const values = (root.dataset.items || "").split("|").filter(Boolean);
            MenuFlyout.Show(root, values.map(value => ({ text: value, value, onClick: item => emit(root, "select", item) })));
            return;
        }

        if (state.menu && !state.menu.contains(target) && !state.menu._anchor?.contains(target)) closeFloating("menu");
        if (state.flyout && !state.flyout.contains(target) && !state.flyout._anchor?.contains(target)) closeFloating("flyout");
        if (state.tip && !state.tip.contains(target) && !state.tip._anchor?.contains(target)) closeFloating("tip");
        if (state.calendar && !state.calendar.contains(target) && !target.closest(".fluent-CalendarDatePicker")) closeCalendar();
    }

    function onKeyDown(event) {
        const target = event.target;
        if (event.key === "Escape") {
            closeFloating("menu", true);
            closeFloating("flyout", true);
            closeFloating("tip", true);
            closeCalendar(true);
            const navigation = document.querySelector(".fluent-NavigationView[data-narrow='true'][data-open='true']");
            if (navigation) {
                navigation.dataset.open = "false";
                const fab = $(".fluent-NavigationView__fab", navigation);
                if (fab) {
                    fab.setAttribute("aria-expanded", "false");
                    fab.focus();
                }
            }
        }
        if (target.matches?.(".fluent-ToggleSwitch[tabindex],.fluent-ToggleButton[tabindex],.fluent-PillButton[tabindex]") && (event.key === " " || event.key === "Enter")) {
            event.preventDefault();
            target.click();
        }
        const combo = target.closest?.(".fluent-ComboBox");
        if (combo && ["ArrowDown", "Enter"].includes(event.key)) {
            event.preventDefault();
            openCombo(combo);
            return;
        }
        if (target.matches?.(".fluent-MenuFlyout__item") && ["ArrowDown", "ArrowUp", "Home", "End"].includes(event.key)) {
            const menu = target.closest(".fluent-MenuFlyout");
            const items = $$(".fluent-MenuFlyout__item:not(:disabled)", menu);
            const index = items.indexOf(target);
            const nextIndex = event.key === "Home" ? 0 : event.key === "End" ? items.length - 1 : (index + (event.key === "ArrowDown" ? 1 : -1) + items.length) % items.length;
            if (items[nextIndex]) {
                event.preventDefault();
                items[nextIndex].focus();
            }
        }
        if (target.matches?.(".fluent-CheckBox") && event.key === " ") {
            event.preventDefault();
            target.click();
        }
        if (target.matches?.(".fluent-RadioButton") && ["ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown"].includes(event.key)) {
            const radios = radioGroup(target).filter(item => !isDisabled(item));
            const index = radios.indexOf(target);
            if (radios.length) {
                event.preventDefault();
                const direction = ["ArrowRight", "ArrowDown"].includes(event.key) ? 1 : -1;
                const next = radios[(index + direction + radios.length) % radios.length];
                next.focus();
                next.click();
            }
        }
        if (target.matches?.(".fluent-TreeView__item") && !isDisabled(target)) {
            const tree = target.closest(".fluent-TreeView");
            if (!tree) return;
            const caret = $(".fluent-TreeView__caret", target);
            const group = target.nextElementSibling;
            if (event.key === " " || event.key === "Enter") {
                event.preventDefault();
                target.click();
            } else if (event.key === "ArrowRight" && caret && group && group.matches("[role='group'],.fluent-TreeView__children,.dx-tree-children")) {
                event.preventDefault();
                if (group.hidden) {
                    group.hidden = false;
                    caret.dataset.open = "true";
                    target.setAttribute("aria-expanded", "true");
                } else {
                    group.querySelector(".fluent-TreeView__item")?.focus();
                }
            } else if (event.key === "ArrowLeft") {
                const parentGroup = target.parentElement?.closest("[role='group'],.fluent-TreeView__children,.dx-tree-children");
                if (caret && group && group.matches("[role='group'],.fluent-TreeView__children,.dx-tree-children") && !group.hidden) {
                    event.preventDefault();
                    group.hidden = true;
                    caret.dataset.open = "false";
                    target.setAttribute("aria-expanded", "false");
                } else if (parentGroup?.previousElementSibling?.matches(".fluent-TreeView__item")) {
                    event.preventDefault();
                    parentGroup.previousElementSibling.focus();
                }
            } else if (["ArrowUp", "ArrowDown", "Home", "End"].includes(event.key)) {
                const visibleItems = $$(".fluent-TreeView__item", tree).filter(item => !item.closest("[hidden]"));
                const index = visibleItems.indexOf(target);
                const nextIndex = event.key === "Home" ? 0 : event.key === "End" ? visibleItems.length - 1 : Math.max(0, Math.min(visibleItems.length - 1, index + (event.key === "ArrowDown" ? 1 : -1)));
                if (visibleItems[nextIndex]) {
                    event.preventDefault();
                    visibleItems[nextIndex].focus();
                }
            }
        }
        if (target.matches?.(".fluent-ListView__item") && !isDisabled(target) && ["ArrowUp", "ArrowDown", "Home", "End"].includes(event.key)) {
            const root = target.closest(".fluent-ListView");
            if (!root) return;
            const items = $$(".fluent-ListView__item", root).filter(item => !isDisabled(item));
            const index = items.indexOf(target);
            const nextIndex = event.key === "Home" ? 0 : event.key === "End" ? items.length - 1 : Math.max(0, Math.min(items.length - 1, index + (event.key === "ArrowDown" ? 1 : -1)));
            if (items[nextIndex]) {
                event.preventDefault();
                items[nextIndex].focus();
            }
        }
        if (target.matches?.(".fluent-ListView__item") && !isDisabled(target) && (event.key === " " || event.key === "Enter")) {
            event.preventDefault();
            target.click();
        }
        if (target.matches?.(".fluent-Pivot__item,.fluent-SegmentedControl__item") && !isDisabled(target) && ["ArrowLeft", "ArrowRight"].includes(event.key)) {
            const pivot = target.matches(".fluent-Pivot__item");
            const root = target.closest(pivot ? ".fluent-Pivot" : ".fluent-SegmentedControl");
            if (!root) return;
            const selector = pivot ? ".fluent-Pivot__item" : ".fluent-SegmentedControl__item";
            const items = $$(selector, root).filter(item => !isDisabled(item));
            const index = items.indexOf(target);
            const next = items[(index + (event.key === "ArrowRight" ? 1 : -1) + items.length) % items.length];
            if (next) {
                event.preventDefault();
                next.focus();
                next.click();
            }
        }
        if (target.matches?.(".fluent-Card--clickable") && (event.key === " " || event.key === "Enter")) {
            event.preventDefault();
            target.click();
        }
        if (target.matches?.(".fluent-NavigationView__item")) {
            const root = target.closest(".fluent-NavigationView");
            if (!root) return;
            const items = $$(".fluent-NavigationView__item", root);
            const index = items.indexOf(target);
            if (event.key === "Enter" || event.key === " ") {
                event.preventDefault();
                target.click();
            } else if (["ArrowUp", "ArrowDown", "Home", "End"].includes(event.key)) {
                const nextIndex = event.key === "Home" ? 0 : event.key === "End" ? items.length - 1 : Math.max(0, Math.min(items.length - 1, index + (event.key === "ArrowDown" ? 1 : -1)));
                if (items[nextIndex]) {
                    event.preventDefault();
                    items[nextIndex].focus();
                }
            }
        }
        if (target.matches?.(".fluent-NavigationView__scrim") && (event.key === "Enter" || event.key === " ")) {
            event.preventDefault();
            target.click();
        }
        if (target.matches?.(".fluent-Breadcrumb__item")) {
            const root = target.closest(".fluent-Breadcrumb");
            if (!root) return;
            const items = $$(".fluent-Breadcrumb__item", root);
            const index = items.indexOf(target);
            if (event.key === "Enter" || event.key === " ") {
                event.preventDefault();
                target.click();
            } else if (["ArrowLeft", "ArrowRight"].includes(event.key)) {
                const next = items[index + (event.key === "ArrowRight" ? 1 : -1)];
                if (next) {
                    event.preventDefault();
                    next.focus();
                }
            }
        }
        if (target.matches?.(".fluent-TabView__tab") && ["ArrowLeft", "ArrowRight"].includes(event.key)) {
            const root = target.closest(".fluent-TabView");
            if (!root) return;
            const tabs = $$(".fluent-TabView__tab", root);
            const index = tabs.indexOf(target);
            const next = tabs[(index + (event.key === "ArrowRight" ? 1 : -1) + tabs.length) % tabs.length];
            next.focus(); activateTab(next);
        }
    }

    function updateSlider(input, notify = false) {
        const root = input.closest(".fluent-Slider");
        if (!root) return;
        const min = input.min === "" ? 0 : Number(input.min);
        const max = input.max === "" ? 100 : Number(input.max);
        const value = Number(input.value);
        const percent = max === min ? 0 : clamp((value - min) / (max - min) * 100, 0, 100);
        const passed = $(".fluent-Slider__passed", root);
        const handle = $(".fluent-Slider__handle", root);
        if (passed) passed.style.width = percent + "%";
        if (handle) handle.style.left = percent + "%";
        root.setAttribute("aria-valuenow", String(value));
        if (notify) emit(root, "fluent-input", { value });
    }

    function onInput(event) {
        const input = event.target;
        if (input.matches(".fluent-Slider input[type='range']")) updateSlider(input, true);
        if (input.matches(".fluent-SpinBox input")) emit(input.closest(".fluent-SpinBox"), "input", { value: input.value });
    }

    function init(root = document) {
        if (root && typeof root.querySelectorAll === "function") process(root);
        collect(root, ".fluent-Slider").forEach(slider => {
            const input = $("input[type='range']", slider);
            if (input) updateSlider(input);
        });
        collect(root, ".fluent-TabView").forEach(view => {
            const tabs = $$(".fluent-TabView__tab", view);
            if (tabs.length) activateTab(tabs.find(tab => tab.dataset.active === "true") || tabs[0], false);
        });
        collect(root, ".fluent-FlipView").forEach(view => {
            const dots = $$(".fluent-FlipView__dot", view);
            const stage = $(".fluent-FlipView__stage", view);
            if (stage && !view._fluentItems) view._fluentItems = Array.from(stage.children).map(node => node.cloneNode(true));
            if (view._fluentItems?.length) {
                const index = clamp(Number(view.dataset.index) || 0, 0, view._fluentItems.length - 1);
                view.dataset.index = String(index);
                if (stage && !view._fluentInitialized) {
                    stage.replaceChildren(view._fluentItems[index].cloneNode(true));
                    view._fluentInitialized = true;
                }
                dots.forEach((dot, dotIndex) => {
                    dot.dataset.index = String(dotIndex);
                    dot.dataset.active = String(dotIndex === index);
                });
            }
        });
        collect(root, ".fluent-ListView").forEach(list => {
            if (!list.hasAttribute("role")) list.setAttribute("role", "listbox");
            const items = $$(".fluent-ListView__item", list);
            const selectedExists = items.some(item => item.dataset.selected === "true");
            items.forEach((item, index) => {
                if (!item.hasAttribute("role")) item.setAttribute("role", "option");
                const selected = item.dataset.selected === "true";
                item.setAttribute("aria-selected", String(selected));
                item.tabIndex = selected || (!selectedExists && index === 0) ? 0 : -1;
            });
        });
        collect(root, ".fluent-ToolTip").forEach(tip => {
            const anchor = tip.parentElement;
            if (anchor) wireToolTip(anchor);
        });
        collect(root, ".fluent-ToolTip-anchor").forEach(wireToolTip);
    }

    const API = Object.freeze({
        version: "1.0.0",
        Initialize: init,
        ContentDialog,
        Flyout,
        MenuFlyout,
        TeachingTip,
        InfoBar,
        ToolTip,
        ClosePopups() {
            closeFloating("menu"); closeFloating("flyout"); closeFloating("tip"); closeCalendar();
        },
        SetProgress(element, value) {
            if (!isElement(element)) throw new TypeError("SetProgress requires an element.");
            const number = clamp(Number(value) || 0, 0, 100);
            const bar = element.matches(".fluent-ProgressBar__bar") ? element : $(".fluent-ProgressBar__bar", element);
            const arc = element.matches(".fluent-ProgressRing__arc") ? element : $(".fluent-ProgressRing__arc", element);
            if (bar) bar.style.width = number + "%";
            if (arc) updateProgressRing(arc, number);
            element.dataset.value = String(number);
            element.setAttribute("role", "progressbar");
            element.setAttribute("aria-valuemin", "0");
            element.setAttribute("aria-valuemax", "100");
            element.setAttribute("aria-valuenow", String(number));
        },
        SetChecked(element, checked) {
            if (!isElement(element)) throw new TypeError("SetChecked requires an element.");
            const value = !!checked;
            if (element.matches(".fluent-RadioButton")) {
                radioGroup(element).forEach(item => {
                    const selected = value && item === element;
                    item.dataset.checked = String(selected);
                    item.setAttribute("aria-checked", String(selected));
                    item.tabIndex = selected ? 0 : -1;
                });
                emit(element, "fluent-change", { checked: value });
                emit(element, "change", { checked: value });
                return;
            }
            toggleState(element, value);
        },
        SetValue(element, value) {
            if (!isElement(element)) throw new TypeError("SetValue requires an element.");
            const text = String(value ?? "");
            if (element.matches(".fluent-Slider")) {
                const input = $("input[type='range']", element);
                if (input) {
                    input.value = text;
                    updateSlider(input);
                    emit(element, "change", { value: input.value });
                    return;
                }
            }
            if (element.matches(".fluent-SpinBox")) {
                const input = $("input", element);
                if (input) {
                    input.value = text;
                    input.dispatchEvent(new Event("input", { bubbles: true }));
                    input.dispatchEvent(new Event("change", { bubbles: true }));
                    return;
                }
            }
            if (element.matches(".fluent-ComboBox")) {
                const input = $(".fluent-ComboBox__input", element);
                if (input) input.value = text;
                else {
                    const label = Array.from(element.children).find(child => !child.classList.contains("fluent-ComboBox__chevron"));
                    if (label) label.textContent = text;
                }
                const index = (element.dataset.items || "").split("|").indexOf(text);
                if (index >= 0) element.dataset.selectedIndex = String(index);
                emit(element, "change", { value: text, index });
                return;
            }
            if (element.matches(".fluent-CalendarDatePicker")) {
                element.dataset.date = text;
                const label = $(".fluent-CalendarDatePicker__text", element);
                if (label) label.textContent = text;
                emit(element, "change", { value: text });
                return;
            }
            if ("value" in element) {
                element.value = value;
                element.dispatchEvent(new Event("input", { bubbles: true }));
                element.dispatchEvent(new Event("change", { bubbles: true }));
            } else {
                element.dataset.value = text;
                emit(element, "change", { value });
            }
        }
    });

    Object.assign(window, {
        MsintXUI: API,
        ContentDialog,
        Flyout,
        MenuFlyout,
        TeachingTip,
        InfoBar,
        ToolTip,
        OK, OKCancel, YesNo, YesNoCancel
    });

    function initialize() {
        if (state.initialized || !document.body) return;
        state.initialized = true;
        init(document.body);
        document.addEventListener("click", onClick);
        document.addEventListener("keydown", onKeyDown);
        document.addEventListener("input", onInput);
        document.addEventListener("change", event => {
            if (event.target.matches(".fluent-Slider input[type='range'],.fluent-SpinBox input,.fluent-TextBox,.fluent-TextArea")) {
                emit(event.target, "fluent-change", { value: event.target.value });
            }
        });
        state.observer = new MutationObserver(records => {
            for (const record of records) {
                record.addedNodes.forEach(node => {
                    if (node instanceof Element) init(node);
                });
                if (record.type === "attributes" && record.target instanceof Element) {
                    const container = record.target.closest(".fluent-ComboBox,.fluent-Slider,.fluent-SpinBox,.fluent-CalendarDatePicker,.fluent-ProgressBar,.fluent-TabView,.fluent-Pivot,.fluent-SegmentedControl,.fluent-Breadcrumb,.fluent-ListView,.fluent-TreeView,.fluent-FlipView,.fluent-ToolTip-anchor") || record.target;
                    init(container);
                }
            }
        });
        state.observer.observe(document.body, {
            childList: true,
            subtree: true
        });
    }

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", initialize, { once: true });
    } else {
        initialize();
    }
})();