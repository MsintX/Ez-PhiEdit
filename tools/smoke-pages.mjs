import assert from 'node:assert/strict';
import { readdir, readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { join, relative } from 'node:path';
import { parse } from '../src/core/vendor/acorn.mjs';

const root = new URL('../dist/', import.meta.url);
const entries = await readdir(root, { recursive: true, withFileTypes: true });
const site = new URL('https://example.com/Ez-PhiEdit/');
const names = new Set(entries.filter(entry => entry.isFile())
  .map(entry => relative(fileURLToPath(root), join(entry.parentPath, entry.name)).replaceAll('\\', '/')));

for (const file of [
  'index.html', 'styles.css', 'fluent-override.css', 'fluent-adapter.js', 'LICENSE', 'NOTICE', '.nojekyll',
  'assets/fluentweb/fluent/fluent.css', 'assets/fluentweb/MsintX.UI.js', 'assets/fluentweb/fluent-icons.js', 'assets/fluentweb/icons/Accept_black.svg', 'assets/fluentweb/LICENSE', 'assets/fluentweb/NOTICE',
  'src/ui/app.mjs', 'src/ui/agent-markdown.mjs', 'src/platform/builtin-packages.mjs',
  'protocols/ANIMATION-CURVES-PROTOCOL.zh-CN.md',
  'protocols/VIDEO-RENDER.zh-CN.md', 'protocols/CHART-VERSION-CONTROL.zh-CN.md'
]) assert.ok(names.has(file), file);

for (const forbidden of [
  'assets/mods/index.json', 'schemas/mod-v1.schema.json', 'schemas/mod-api-v1.d.ts',
  'src/ui/mod-manager.mjs', 'src/ui/mod-runtime.mjs', 'src/ui/agent-panel.mjs',
  'src/ui/collaboration.mjs', 'src/ui/dictation.mjs', 'assets/agent-source.json',
  'src/platform/builtin-skin-layout.mjs'
]) assert.ok(!names.has(forbidden), 'extension runtime must not ship: ' + forbidden);

const app = await readFile(new URL('src/ui/app.mjs', root), 'utf8');
assert.ok(!/new (?:AgentPanel|ModManager|CollaborationPanel|DictationInput)\s*\(/.test(app));
for (const marker of ['mods', 'emitModHook', 'agentPanel', 'dictationInput', 'collaboration', 'playtestPanel', 'rpenPlaytest', 'aiTool', 'ai-tool']) {
  assert.ok(!app.includes(marker), 'extension hook remains in editor entry: ' + marker);
}
assert.ok(!app.includes("ai-tool"));
const settings = await readFile(new URL('src/ui/settings.mjs', root), 'utf8');
assert.ok(!settings.includes('createDictationSettings'));
const index = await readFile(new URL('index.html', root), 'utf8');
assert.ok(index.includes('<title>Ez:PhiEdit</title>'));
assert.ok(index.includes('./assets/fluentweb/fluent/fluent.css'));
assert.ok(index.includes('./assets/fluentweb/MsintX.UI.js'));
assert.ok(index.includes('./assets/fluentweb/fluent-icons.js'));
assert.ok(index.includes('./fluent-override.css'));
assert.ok(index.includes('./fluent-adapter.js'));
assert.ok(!index.includes('id="mods-open"'));
assert.ok(!index.includes('id="ai-tab"'));
assert.ok(!index.includes('data-panel="collaboration"'));

function checkReference(reference, file) {
  if (/^(?:[a-z]+:|#|data:)/i.test(reference)) return;
  const resolved = new URL(reference.split(/[?#]/, 1)[0], new URL(file, site));
  assert.ok(resolved.href.startsWith(site.href), file + ': reference escapes site: ' + reference);
  const path = decodeURIComponent(resolved.href.slice(site.href.length));
  assert.ok(names.has(path), file + ': missing resource: ' + reference);
}

for (const name of names) {
  if (name.startsWith('protocols/') && name.endsWith('.md')) {
    const source = await readFile(new URL(name, root), 'utf8');
    for (const match of source.matchAll(/\]\(([^)\s]+)(?:#[^)]*)?\)/g)) checkReference(match[1], name);
  }
  if (!/\.(?:mjs|js|html|css)$/.test(name)) continue;
  const source = await readFile(new URL(name, root), 'utf8');
  if (name.endsWith('.mjs')) {
    const ast = parse(source, { ecmaVersion: 'latest', sourceType: 'module' });
    for (const node of ast.body) {
      if (!['ImportDeclaration', 'ExportNamedDeclaration', 'ExportAllDeclaration'].includes(node.type) || !node.source) continue;
      const specifier = node.source.value;
      assert.ok(!specifier.startsWith('@rpen/'), name + ': extension alias remains: ' + specifier);
      if (specifier.startsWith('.')) checkReference(specifier, name);
    }
    for (const match of source.matchAll(/import\(\s*(['"])(\.{1,2}\/[^'"]+)\1\s*\)/g)) {
      checkReference(match[2], name);
    }
  } else {
    const expressions = name.endsWith('.html')
      ? [/(?:src|href)="([^"#]+)"/g]
      : [/url\(['"]?([^'"\\)]+)['"]?\)/g];
    for (const expression of expressions)
      for (const match of source.matchAll(expression)) checkReference(match[1], name);
  }
}
console.log('Ez:PhiEdit Pages artifact verified: ' + names.size + ' files; FluentWeb assets present and extension runtimes excluded.');
