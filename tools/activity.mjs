// 푸시 한 번을 요약해서 dashboard/activity.js 맨 앞에 붙인다. GitHub Actions(activity.yml)에서 실행.
// 요약은 규칙 기반: 누가 · 어느 브랜치 · 커밋 몇 개 · 어떤 영역 파일이 바뀌었나 · 커밋 제목.
import fs from 'node:fs';
import { execSync } from 'node:child_process';

const FILE = 'dashboard/activity.js';
const PREFIX = 'window.DESKMOSS_ACTIVITY = ';
const KEEP = 200;

const ev = JSON.parse(fs.readFileSync(process.env.GITHUB_EVENT_PATH, 'utf8'));
const commits = (ev.commits || []).filter((c) => !c.message.startsWith('chore(activity)'));
if (!commits.length) {
  console.log('요약할 커밋 없음');
  process.exit(0);
}

function area(path) {
  if (path.startsWith('src/') || path === 'CMakeLists.txt') return '코드';
  if (path.startsWith('tests/')) return '테스트';
  if (path.startsWith('docs/art/')) return '아트';
  if (path.startsWith('docs/') || path.endsWith('.md')) return '문서';
  if (path.startsWith('dashboard/')) return '대시보드';
  if (path.startsWith('.github/') || path.startsWith('tools/') || path.endsWith('.bat')) return '빌드·자동화';
  return '기타';
}

// 푸시 이벤트에는 파일 목록이 비어 오는 경우가 있어 git 으로 직접 구한다
function changedFiles() {
  const sh = (cmd) => execSync(cmd, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim();
  try {
    sh(`git fetch --quiet origin ${ev.after}`);
    const zero = /^0+$/.test(ev.before || '0');
    const range = zero ? `origin/main...${ev.after}` : `${ev.before} ${ev.after}`;
    return sh(`git diff --name-only ${range}`).split('\n').filter(Boolean);
  } catch (e) {
    const list = [];
    for (const c of commits) list.push(...(c.added || []), ...(c.modified || []), ...(c.removed || []));
    return list;
  }
}
const files = new Set(changedFiles());
const areas = {};
for (const p of files) areas[area(p)] = (areas[area(p)] || 0) + 1;

const branch = (ev.ref || '').replace('refs/heads/', '');
const who = (ev.pusher && ev.pusher.name) || (ev.sender && ev.sender.login) || '?';
const titles = commits.map((c) => c.message.split('\n')[0]);
const areaText = Object.entries(areas).sort((a, b) => b[1] - a[1]).map(([k, n]) => `${k} ${n}`).join(' · ');
const shown = titles.slice(0, 5).join(' / ') + (titles.length > 5 ? ` 외 ${titles.length - 5}개` : '');

const entry = {
  at: commits[commits.length - 1].timestamp || new Date().toISOString(),
  who,
  branch,
  n: commits.length,
  areas,
  titles: titles.slice(0, 10),
  url: ev.compare || '',
  summary: `${who} 님이 ${branch} 에 커밋 ${commits.length}개 — 파일 ${files.size}개 (${areaText}). ${shown}`,
};

let list = [];
if (fs.existsSync(FILE)) {
  const raw = fs.readFileSync(FILE, 'utf8');
  const i = raw.indexOf(PREFIX);
  if (i >= 0) list = JSON.parse(raw.slice(i + PREFIX.length).trim().replace(/;$/, ''));
}
list.unshift(entry);
list = list.slice(0, KEEP);
fs.writeFileSync(
  FILE,
  '// 자동 생성 — 손으로 고치지 않는다. 푸시될 때마다 .github/workflows/activity.yml 이 맨 앞에 붙인다.\n' +
    PREFIX + JSON.stringify(list, null, 1) + ';\n',
);
console.log(entry.summary);
if (process.env.GITHUB_STEP_SUMMARY) fs.appendFileSync(process.env.GITHUB_STEP_SUMMARY, `### 작업 요약\n\n${entry.summary}\n`);
