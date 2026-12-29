// Run from the project root with Node.js. Use the same encoder as the web UI.
const fs = require('node:fs');
const vm = require('node:vm');
const context = vm.createContext({console});
for (const script of ['data/omggif.js', 'data/animation.js'])
  vm.runInContext(fs.readFileSync(script, 'utf8'), context);
for (const path of process.argv.slice(2)) {
  if (!/\.gif$/i.test(path)) throw Error('Expected a .gif file');
  const output = 'data/anims/' + require('node:path').basename(path).replace(/\.gif$/i, '.anim');
  fs.writeFileSync(output, context.encodeAnimation(fs.readFileSync(path)));
}
