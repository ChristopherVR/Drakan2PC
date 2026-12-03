// Synthetic only: per-arena menu pictures in an Order of the Flame pack (the LVL builder is stubbed, no game data).
import { describe, expect, it, vi } from 'vitest';

vi.mock('@drakan/formats', async (orig) => ({
    ...(await orig<typeof import('@drakan/formats')>()),
    buildPs2Lvl: async () => new Uint8Array([1, 2, 3]),
}));

import { buildPs2Txd, decodePng, type SrscReader } from '@drakan/formats';
import { buildOotfPack, newDraft, ootfCrystalIcons, previewFileName } from '../src/index.ts';

const template = { entries: [] } as unknown as SrscReader;
const blob = (async () => new Uint8Array()) as never;
const meta = { id: 'ootf-test', name: 'Test', target: { profile: 'pal' } } as never;
const png = new Uint8Array([0x89, 0x50, 0x4e, 0x47]);
const arena = (name: string) => ({ ...newDraft('x'), name });
const level = (title: string, extra: object) => ({ title, parts: { report: { warnings: [] } } as never, ...extra });

it('extracts the authored crystal tiles in inventory order and preserves their transparency', async () => {
    const bitmap = new Uint8Array(54 + 128 * 128 * 3);
    const header = new DataView(bitmap.buffer);
    header.setUint32(0, 128, true);
    header.setUint32(4, 128, true);
    header.setUint32(8, 128 * 3, true);
    header.setUint16(12, 24, true);
    for (const [x, color] of [
        [0, [33, 0, 0]],
        [32, [0, 66, 0]],
        [64, [0, 0, 99]],
    ] as const)
        bitmap.set(color, 54 + (63 * 128 + x) * 3);
    const resource = buildPs2Txd([{ id: 4135, body: bitmap }]);
    const files = await ootfCrystalIcons({ read: async () => resource }, [
        { name: 'Lightning Crystal', classId: 10, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'Ice Crystal', classId: 11, file: 'RESOURES.ODB', rfl: 171 },
        { name: 'Fire Crystal', classId: 12, file: 'RESOURES.ODB', rfl: 171 },
    ]);
    const pixels = Object.values(files).map((file) => [...decodePng(file).rgba.subarray(0, 8)]);
    expect(pixels).toEqual([
        [33, 0, 0, 255, 0, 0, 0, 0],
        [0, 66, 0, 255, 0, 0, 0, 0],
        [0, 0, 99, 255, 0, 0, 0, 0],
    ]);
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
