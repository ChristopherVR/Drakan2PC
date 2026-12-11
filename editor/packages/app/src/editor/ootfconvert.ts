// The heavy half of "Import Order of the Flame levels": reading the install, converting the levels and building the mod
// pack. It runs in `ootfworker.ts` so the editor stays responsive; the dialog only shows the progress and the result.

import {
    buildOotfPack,
    ootfArenaFromPc,
    ootfCredits,
    ootfCrystalIcons,
    ootfSubtitleTable,
    previewFileName,
    type ModMeta,
    type OotfPack,
} from '@drakan/editor-core';
import {
    SrscReader,
    ps2BlobFor,
    convertOotfLevels,
    loadPcLevel,
    parseLevelHeader,
    pcLevelName,
    type PcFileSource,
    type OotfLanguage,
    type Ps2ModelSwapOptions,
    type LevelMapOverride,
    type Ps2TextureSwapOptions,
    type AuthoredModel,
    type RgbaImage,
    authoredProblem,
    decodePng,
} from '@drakan/formats';
import { OOTF_DIALOG_OPTIONS, ootfDiscContext } from './ootfdisc.ts';

// Authored replacement meshes made in Blender (scripts/buildtool/kit/models, formats ootfauthored.ts): geometry only, the
// converter takes their textures and weights from the player's own models. Loaded when a conversion runs, not with the editor.
const AUTHORED_FILES = import.meta.glob<AuthoredModel>('../../../../../scripts/buildtool/kit/models/*.json', {
    import: 'default',
});

const AUTHORED_IMAGES = import.meta.glob<string>('../../../../../scripts/buildtool/kit/models/*.png', {
    query: '?url',
    import: 'default',
});

const BUNDLED_SUBTITLES = import.meta.glob('../../../../../scripts/buildtool/kit/subtitles/*.json', {
    import: 'default',
});

export async function loadBundledOotfSubtitles(language: OotfLanguage): Promise<unknown> {
    return BUNDLED_SUBTITLES[`../../../../../scripts/buildtool/kit/subtitles/${language}.json`]?.();
}

async function authoredModels(): Promise<AuthoredModel[]> {
    const all = await Promise.all(Object.values(AUTHORED_FILES).map((load) => load()));
    const imageUrl = new Map(Object.entries(AUTHORED_IMAGES).map(([path, load]) => [path.split('/').pop()!, load]));
    const out: AuthoredModel[] = [];
    for (const model of all) {
        if (authoredProblem(model) !== null) continue;
        // the model's own textures: PNG files beside it
        const images: Record<string, RgbaImage> = {};
        for (const slot of model.slots) {
            if (slot.texture !== 'image' || !slot.image || images[slot.image]) continue;
            const load = imageUrl.get(slot.image);
            if (!load) throw new Error(`authored model ${model.label}: texture ${slot.image} is missing`);
            const bytes = new Uint8Array(await (await fetch(await load())).arrayBuffer());
            images[slot.image] = decodePng(bytes);
        }
        out.push({ ...model, images });
    }
    return out;
}

/** One file of the player's install: its path below the chosen folder and the file itself. */
export interface InstallFile {
    path: string;
    file: File;
}

export interface ConvertRequest {
    files: InstallFile[];
    /** PC level paths to convert. */
    levels: string[];
    prefix: string;
    /** Template disc level (`ENGLISH\LEVELS\LEVEL0NA`) and its `.LVL`. */
    templateDir: string;
    templateBytes: Uint8Array;
    profile: string | null;
    /** Optional PNG: the campaign's card cover and menu background (previews/campaign-ootf.png, background-ootf.png). */
    cover?: Uint8Array;
    /** Optional menu pictures of the multiplayer maps, by file name (`previewFileName(arena name)`, e.g. from map_previews.py). */
    previews?: Readonly<Record<string, Uint8Array>>;
    /** Drakan 2 textures in place of OotF ones (the dialog's "Drakan 2 textures" section; default the pipeline's: on). */
    ps2Textures?: Ps2TextureSwapOptions;
    /** Drakan 2 characters and weapons in place of OotF ones (the dialog's section; default the pipeline's: on). */
    ps2Models?: Ps2ModelSwapOptions;
    /** Map screen choices by lower-case PC level path (the dialog's "Map screen" section); levels not listed keep their own map. */
    levelMaps?: Record<string, LevelMapOverride>;
    /** true: creatures, barrels and chests drop Drakan 2's gold and trinkets in the campaign (default false: OotF has no shops). */
    treasure?: boolean;
    /** true: Rynn and Arokh speak with their Order of the Flame voices in the campaign (default false: Drakan 2 voices). */
    pcVoices?: boolean;
    /** `off`: the Drakan 2 Wartoks' standing and walking grunts are silent in the campaign (default `drakan2`). */
    wartokIdle?: 'drakan2' | 'off';
}

export interface LevelSummary {
    title: string;
    objectsOut: number;
    objectsIn: number;
    layers: number;
    unmappedClasses: number;
    /** Objects of PC classes kept out on purpose (sky and fog switches, multiplayer pads ...; listed in the notes). */
    keptOut: number;
}

export interface ConvertResult {
    pack: OotfPack;
    summaries: LevelSummary[];
    /** Conversion warnings and pack warnings. */
    notes: string[];
    /** True when a campaign (not only arenas) was converted. */
    campaign: boolean;
    /** Drakan 2 textures used in place of OotF ones. */
    ps2Textures?: { used: { label: string }[] };
    /** Drakan 2 models used in place of OotF ones. */
    ps2Models?: { used: { label: string }[] };
}

export function filesSource(files: readonly InstallFile[]): PcFileSource {
    const byLower = new Map(files.map((f) => [f.path.toLowerCase(), f.file]));
    return {
        read: async (p) => {
            const f = byLower.get(p.toLowerCase());
            return f ? new Uint8Array(await f.arrayBuffer()) : null;
        },
        list: async () => files.map((f) => f.path),
    };
}

/**
 * Convert the requested levels. `readDisc` reads a language-relative file of the opened disc (the template's
 * dependencies); `progress` receives the converter's own log lines.
 */
export async function runConversion(
    req: ConvertRequest,
    readDisc: (path: string) => Promise<Uint8Array | null>,
    progress: (message: string) => void,
): Promise<ConvertResult> {
    if (req.profile !== 'pal' && req.profile !== 'usa') throw new Error('Open a PAL or USA disc before converting.');
    const src = filesSource(req.files);
    const template = await SrscReader.fromBytes(req.templateBytes);
    const tplEntry = template.entries.find((e) => e.type === 0);
    if (!tplEntry) throw new Error('The template level has no header record; choose another template.');
    const header = parseLevelHeader((await template.read(tplEntry)).data);
    const { context, splats } = await ootfDiscContext(template, header, req.templateDir, readDisc);
    // Drakan 2 textures come from the same disc (language-relative paths, as the template's dependencies).
    const result = await convertOotfLevels(
        src,
        req.levels,
        { ...context, readPs2Txd: readDisc },
        {
            ...OOTF_DIALOG_OPTIONS,
            subtitles: await ootfSubtitleTable(src, { loadBundled: loadBundledOotfSubtitles, log: progress }),
            ps2Textures: req.ps2Textures,
            ps2Models: req.ps2Models,
            authoredModels: await authoredModels(),
            levelMaps: req.levelMaps,
            pcVoices: req.pcVoices === true,
            wartokIdle: req.wartokIdle ?? 'drakan2',
            name: (pc) => `${req.prefix}${pcLevelName(pc.header)}`.slice(0, 60),
            log: progress,
        },
    );
    const failed = result.stages.filter((stage) => !stage.ok);
    if (failed.length) throw new Error(`Conversion failed: ${failed.map((s) => `${s.stage}: ${s.error}`).join('; ')}`);
    const inputs = [];
    const summaries: LevelSummary[] = [];
    for (const level of result.levels) {
        const pc = await loadPcLevel(src, level.pcPath);
        const R = level.parts.report;
        summaries.push({
            title: level.title,
            objectsOut: R.objectsOut,
            objectsIn: R.objectsIn,
            layers: R.layers,
            unmappedClasses: R.unmappedClasses.size,
            keptOut: [...(R.omittedClasses?.values() ?? [])].reduce((n, o) => n + o.objects, 0),
        });
        const arena = ootfArenaFromPc(pc, level.title, level) ?? undefined;
        inputs.push({
            title: level.title,
            parts: level.parts,
            splats: level.splats,
            arena,
            preview: arena ? req.previews?.[previewFileName(arena.name)] : undefined,
        });
    }
    const start = result.levels.find((l) => !l.arena);
    const credits = start ? await ootfCredits(src) : undefined;
    const meta: Omit<ModMeta, 'levels'> = {
        id: 'ootf-levels',
        name: 'Order of the Flame levels',
        description: 'Levels converted from Drakan: Order of the Flame.',
        target: { profile: req.profile },
        ...(start ? { campaign: 'ootf', campaignName: 'Drakan: Order of the Flame', campaignStart: start.title } : {}),
        // Rynn has no spells in Order of the Flame: no Spells page, mana orb or casting while the campaign is played
        ...(start ? { campaignSpells: false } : {}),
        // nor gold and trinkets (no shops): defeated creatures, barrels and chests drop only what the OotF data gives them
        ...(start && !req.treasure ? { campaignTreasure: false } : {}),
        // so the screens leave out the gold amount too (the box that keeps the drops keeps it)
        ...(start && !req.treasure ? { campaignGoldCounter: false } : {}),
        // the rendered OotF title theme plays on the title menu while the campaign is chosen
        ...(start && result.music?.title ? { campaignTitleMusic: result.music.title } : {}),
        ...(start && result.music?.credits ? { campaignCreditsMusic: result.music.credits } : {}),
        ...credits?.artwork,
        // levels of flat picture scenes are shown at the aspect they were framed for
        ...(result.levelAspect ? { levelAspect: result.levelAspect } : {}),
        // exits that close once taken (the church stair to the Book)
        ...(result.oneWayExits?.length ? { oneWayExits: result.oneWayExits } : {}),
    };
    progress('Building the mod pack');
    const pack = await buildOotfPack(meta, template, inputs, ps2BlobFor, {
        splats,
        extraFiles: {
            ...result.files,
            ...credits?.files,
            ...ootfCrystalIcons(result.classPlan?.synthesized ?? []),
        },
    });
    if (credits && !credits.files['credits/credits.txt'])
        pack.warnings.push('Dragon.rrc has no Order of the Flame credits');
    if (start && req.cover?.length) {
        pack.files['previews/campaign-ootf.png'] = req.cover;
        pack.files['previews/background-ootf.png'] = req.cover;
    }
    return {
        pack,
        summaries,
        notes: [...result.warnings, ...pack.warnings],
        campaign: !!start,
        ps2Textures: result.ps2Textures && { used: result.ps2Textures.used.map((u) => ({ label: u.label })) },
        ps2Models: result.ps2Models && { used: result.ps2Models.used.map((u) => ({ label: u.label })) },
    };
}
