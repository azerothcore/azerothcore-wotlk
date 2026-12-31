// specify the needed paths here
const CHANGELOG_PATH = "doc/changelog";
const CHANGELOG_PENDING_PATH = `${CHANGELOG_PATH}/pendings`;
const CHANGELOG_MASTER_FILE = `${CHANGELOG_PATH}/master.md`;
const ACORE_JSON = "./acore.json";

// Upgrade the prerelease version number
// (e.g. 1.0.0-dev.1 -> 1.0.0-dev.2, 1.0.0-dev -> 1.0.0-dev.0)
function nextPrerelease(version: string): string {
  const match = version.match(/^(\d+\.\d+\.\d+-dev)(?:\.(\d+))?$/);
  if (!match) {
    throw new Error(`Unexpected version in ${ACORE_JSON}: ${version}`);
  }
  const next = match[2] === undefined ? 0 : Number(match[2]) + 1;
  return `${match[1]}.${next}`;
}

// read the acore.json file to work with the versioning
const decoder = new TextDecoder("utf-8");
const data = await Deno.readFile(ACORE_JSON);
const acoreInfo = JSON.parse(decoder.decode(data));

let changelogText = await Deno.readTextFile(CHANGELOG_MASTER_FILE);

const currentVersion = acoreInfo.version;

const res=Deno.run({ cmd: [ "git", "rev-parse",
                          "HEAD"],
                   stdout: 'piped',
                   stderr: 'piped',
                   stdin: 'null'  });
await res.status();
const gitVersion = new TextDecoder().decode(await res.output()).trim();


for await (const dirEntry of Deno.readDir(CHANGELOG_PENDING_PATH)) {
  if (!dirEntry.isFile || !dirEntry.name.endsWith(".md")) {
    continue;
  }

  acoreInfo.version = nextPrerelease(acoreInfo.version);

  // read the pending file found and add it at the beginning of the changelog text
  const data = await Deno.readTextFile(
    `${CHANGELOG_PENDING_PATH}/${dirEntry.name}`,
  );
  changelogText = `## ${acoreInfo.version} | Commit: [${gitVersion}](https://github.com/azerothcore/azerothcore-wotlk/commit/${gitVersion})\n\n${data}\n${changelogText}`;

  // remove the pending file
  await Deno.remove(`${CHANGELOG_PENDING_PATH}/${dirEntry.name}`);
}

// write to acore.json and master.md only if new version is available
if (currentVersion != acoreInfo.version) {
  console.log(`Changelog version upgraded from ${currentVersion} to ${acoreInfo.version}`)
  Deno.writeTextFile(CHANGELOG_MASTER_FILE, changelogText);
  Deno.writeTextFile(ACORE_JSON, JSON.stringify(acoreInfo, null, 2)+"\n");
} else {
  console.log("No changelogs to add")
}
