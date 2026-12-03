// Synthetic only: per-arena menu pictures in an Order of the Flame pack (the LVL builder is stubbed, no game data).
import { describe, expect, it, vi } from 'vitest';

vi.mock('@drakan/formats', async (orig) => ({
    ...(await orig<typeof import('@drakan/formats')>()),
    buildPs2Lvl: async () => new Uint8Array([1, 2, 3]),
}));

import { decodePng, type SrscReader } from '@drakan/formats';
import { buildOotfPack, newDraft, ootfCrystalIcons, previewFileName } from '../src/index.ts';

const template = { entries: [] } as unknown as SrscReader;
const blob = (async () => new Uint8Array()) as never;
const meta = { id: 'ootf-test', name: 'Test', target: { profile: 'pal' } } as never;
const png = new Uint8Array([0x89, 0x50, 0x4e, 0x47]);
const arena = (name: string) => ({ ...newDraft('x'), name });
const level = (title: string, extra: object) => ({ title, parts: { report: { warnings: [] } } as never, ...extra });

it('renders distinct antialiased crystal art and shares Fire art with its level alias', () => {
    const files = ootfCrystalIcons([
        { name: 'Lightning Crystal', classId: 10, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'Ice Crystal', classId: 11, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'Fire Crystal', classId: 12, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'FIRE!', classId: 13, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'Fire Crystal', classId: 14, file: 'SYSTEM.ODB', rfl: 171 },
    ]);
    const [lightning, ice, fire, alias] = [10, 11, 12, 13].map((id) => files[`previews/ootf-crystal-${id}.png`]!);
    expect(Object.keys(files)).toHaveLength(4);
    expect(alias).toBe(fire);
    expect(lightning).not.toEqual(ice);
    expect(ice).not.toEqual(fire);
    for (const file of [lightning, ice, fire]) {
        const { width, height, rgba } = decodePng(file!);
        expect([width, height]).toEqual([192, 192]);
        expect([...rgba.subarray(0, 4)]).toEqual([0, 0, 0, 0]);
        expect(rgba.some((value, i) => i % 4 === 3 && value > 0 && value < 255)).toBe(true);
    }
    const { width, rgba } = decodePng(lightning!);
    const alpha = rgba.filter((_, i) => i % 4 === 3);
    const tip = alpha.findIndex((a) => a >= 128);
    const base = alpha.length - 1 - alpha.reverse().findIndex((a) => a >= 128);
    expect(Math.abs((tip % width) - (base % width))).toBeLessThan(4);
});

describe('buildOotfPack arena pictures', () => {
    it('ships a picture under previews/<safe arena name>.png next to the map', async () => {
        const pack = await buildOotfPack(
            meta,
            template,
            [level('OotF - Test Arena (air)', { arena: arena('Test Arena (air)'), preview: png })],
            blob,
            { splats: {} },
        );
        const key = `previews/${previewFileName('Test Arena (air)')}`;
        expect(key).toBe('previews/Test_Arena__air_.png');
        expect(pack.files[key]).toEqual(png);
        expect(Object.keys(pack.files).some((f) => f.startsWith('maps/'))).toBe(true);
    });

    it('ignores a picture on a level without an arena and skips empty ones', async () => {
        const pack = await buildOotfPack(
            meta,
            template,
            [level('OotF 01', { preview: png }), level('OotF - B', { arena: arena('B'), preview: new Uint8Array() })],
            blob,
            { splats: {} },
        );
        expect(Object.keys(pack.files).filter((f) => f.startsWith('previews/'))).toEqual([]);
        expect(pack.warnings.some((w) => w.includes('no arena'))).toBe(true);
    });
});
