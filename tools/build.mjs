import { mkdir, cp, readFile, writeFile, rm, readdir } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { join } from 'node:path';

const root = fileURLToPath(new URL('../', import.meta.url));
const output = join(root, 'dist');
const pages = process.argv.includes('--pages');
await rm(output, { recursive: true, force: true });
await mkdir(output, { recursive: true });
for (const name of ['src/core', 'src/application', 'src/platform', 'src/ui', 'src/locales', 'src/i18n.mjs', 'assets', 'index.html', 'styles.css', 'fluent-override.css', 'fluent-adapter.js', 'LICENSE', 'NOTICE', 'protocols', 'schemas']) {
  await mkdir(join(output, name, '..'), { recursive: true });
  if (pages && name === 'protocols') {
    await mkdir(join(output, name), { recursive: true });
    for (const protocol of [
      'ANIMATION-CURVES-PROTOCOL.zh-CN.md',
      'VIDEO-RENDER.zh-CN.md',
      'CHART-VERSION-CONTROL.zh-CN.md',
      'AUDIO-SEPARATION.zh-CN.md',
      'LARGE-CHART-PREVIEW.zh-CN.md',
      'EDITOR-SKIN-PROTOCOL.zh-CN.md',
      'GLOBAL-EVENTS-PROTOCOL.zh-CN.md'
    ]) await cp(join(root, name, protocol), join(output, name, protocol));
  } else await cp(join(root, name), join(output, name), { recursive: true });
}
await writeFile(join(output, '.nojekyll'), '');
await rm(join(output, 'assets/mods'), { recursive: true, force: true });
await rm(join(output, 'schemas/mod-api-v1.d.ts'), { force: true });
await rm(join(output, 'schemas/mod-v1.schema.json'), { force: true });
async function pruneExtensionModules(directory) {
  const entries = await readdir(directory, { withFileTypes: true });
  for (const entry of entries) {
    const path = join(directory, entry.name);
    if (entry.isDirectory()) {
      await pruneExtensionModules(path);
      const remaining = await readdir(path);
      if (!remaining.length) await rm(path, { recursive: true, force: true });
    } else if ((/^(?:agent(?:[-.]|$)|collaboration(?:[-.]|$)|mod-(?:api|hooks|manager|package|runtime)|mods\.mjs$|playtest-|dictation(?:[-.]|$))/i.test(entry.name) && entry.name !== 'agent-markdown.mjs')
      || entry.name === 'builtin-skin-layout.mjs') {
      await rm(path, { force: true });
    }
  }
}
await pruneExtensionModules(join(output, 'src'));
if (!pages) {
  for (const name of ['start.cmd', 'README.md', 'README.en.md', 'GUIDE.zh-CN.md', 'screenshots']) await cp(join(root, name), join(output, name), { recursive: true });
  await mkdir(join(output, 'tools'), { recursive: true });
  await cp(join(root, 'tools/serve.mjs'), join(output, 'tools/serve.mjs'));
  const metadata = JSON.parse(await readFile(join(root, 'package.json'), 'utf8'));
  metadata.scripts = { start: 'node tools/serve.mjs --open', serve: 'node tools/serve.mjs' };
  await writeFile(join(output, 'package.json'), JSON.stringify(metadata, null, 2) + '\n');
  console.log('dist/ 已生成，可复制后用 Node.js 22+ 和现代浏览器运行。');
} else console.log('dist/ 静态网站已生成，仅包含运行文件、内置素材及许可声明。');
