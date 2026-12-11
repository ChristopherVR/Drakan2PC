import { type Iso9660, parseLevelList, parseLevelHeader, sliceSource, SrscReader } from '@drakan/formats';

// USA omits LEVELLST.TXT. Read the level names from the same LVL headers the editor opens.
// Some LEVELS subdirectories contain only shared databases.
export async function discLevels(fs: Iso9660, language: string) {
    const list = await fs.find(`${language}\\LEVELLST.TXT`);
    if (list) return parseLevelList(new TextDecoder('latin1').decode(await fs.read(list)));
    const levels = [];
    for (const dir of await fs.list(language + '\\LEVELS').catch(() => [])) {
        if (!dir.isDir) continue;
        const dirPath = 'LEVELS\\' + dir.name;
        const lvl = (await fs.list(language + '\\' + dirPath)).find((e) => !e.isDir && /\.LVL$/i.test(e.name));
        if (!lvl) continue;
        const reader = await SrscReader.open(sliceSource(fs.source, lvl.extent * 2048, lvl.size));
        const header = reader.entries.find((e) => e.type === 0);
        if (header)
            levels.push({ dirPath, name: parseLevelHeader((await reader.read(header)).data).name.text || dir.name });
    }
    return levels.sort((a, b) => a.dirPath.localeCompare(b.dirPath));
}
