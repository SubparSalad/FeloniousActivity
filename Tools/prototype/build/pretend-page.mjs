// Just enough of a browser's page for the cards that build themselves: a tree, attributes,
// listeners and focus. Node has none of it, and a whole browser is a lot to start for a card.
//
// It has no innerHTML on purpose, so a card that wrote markup would show nothing and fail its test.

export class Node {
  constructor(tag) { Object.assign(this, { tag, children: [], attributes: {}, listeners: {}, className: '', id: '', own: '' }); }
  set textContent(text) { this.own = String(text); this.children = []; }
  get textContent() { return this.own + this.children.map((c) => c.textContent).join(' '); }
  append(...nodes) { this.children.push(...nodes); }
  appendChild(node) { this.children.push(node); return node; }
  replaceChildren(...nodes) { this.children = nodes; this.own = ''; }
  setAttribute(name, value) { this.attributes[name] = String(value); if (name === 'class') this.className = String(value); }
  addEventListener(type, run) { this.listeners[type] = run; }
  focus() { document.activeElement = this; }
  all(test) { return [...(test(this) ? [this] : []), ...this.children.flatMap((c) => c.all(test))]; }
}

// Puts it where the page's code looks for it. Do this before importing a card.
// Hands back the page's head, where a card puts its styles.
export function pretendPage() {
  const head = new Node('head');
  globalThis.document = {
    head,
    activeElement: null,
    createElement: (tag) => new Node(tag),
    createElementNS: (space, tag) => new Node(tag),
    getElementById: (id) => head.all((n) => n.id === id)[0] || null,
  };
  return head;
}
