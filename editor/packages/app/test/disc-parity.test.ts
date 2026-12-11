// Optional live test. No ISO or save data is written to the repository.
import { openAsBlob } from 'node:fs';
import { readFile } from 'node:fs/promises';
import { expect, it, vi } from 'vitest';
import { CommandStack, SetFieldCommand, SaveDocument, buildManifestToml } from '@drakan/editor-core';
import { cellTable, convertEnglishSave, parseSave, playerRegion } from '@drakan/formats';
import type { Api } from '../src/rpc.ts';

for (const region of ['pal', 'usa'] as const) {
    const iso = process.env['DRAKAN_TEST_' + region.toUpperCase() + '_ISO'];
    const save = process.env['DRAKAN_TEST_' + region.toUpperCase() + '_SAVE'];
    it.skipIf(!iso)(
        region + ' editor opens the disc, level, items and journal and targets its own pack',
        async () => {
            let response: { ok: boolean; result: unknown; error: string };
            const worker = {
                onmessage: undefined as undefined | ((evt: unknown) => Promise<void>),
                postMessage: (msg: typeof response) => {
                    response = msg;
                },
            };
            vi.resetModules();
            vi.stubGlobal('self', worker);
            try {
                await import('../src/worker.ts');
                async function call<K extends keyof Api>(
                    method: K,
                    ...args: Parameters<Api[K]>
                ): Promise<ReturnType<Api[K]>> {
                    await worker.onmessage!({ data: { id: 1, method, args } });
                    if (!response.ok) throw new Error(response.error);
                    return response.result as ReturnType<Api[K]>;
                }
                const opened = await call('open', (await openAsBlob(iso!)) as File);
                expect(opened.profile?.profile).toBe(region);
                const present = opened.levels.filter((l) => l.present);
                expect(present.some((l) => /Surdana/i.test(l.name))).toBe(true);
                if (region === 'usa') expect(present.length).toBeGreaterThanOrEqual(14);
                for (const level of present) {
                    const loaded = await call('loadLevel', level.dirPath);
                    expect(loaded.objects.size, level.name).toBeGreaterThan(0);
                    expect(loaded.layers?.data.length, level.name).toBeGreaterThan(0);
                }
                const items = await call('loadItemCatalog');
                expect(items.classes.length).toBeGreaterThan(0);
                expect(items.classes.some((c) => c.displayName)).toBe(true);
                const story = await call('loadStoryCatalog');
                expect(story.strings.length).toBeGreaterThan(0);
                expect(story.classes.length).toBeGreaterThan(0);
                const manifest = buildManifestToml({
                    id: 'check',
                    target: { profile: region, hash: opened.profile!.hash! },
                });
                expect(manifest).toContain('profile = "' + region + '"');
                expect(manifest).toContain(opened.profile!.hash!);
            } finally {
                vi.unstubAllGlobals();
            }
        },
        90000,
    );
    it.skipIf(!save)(
        region + ' save loads and converts to the other edition',
        async () => {
            const bytes = new Uint8Array(await readFile(save!));
            const doc = SaveDocument.open(bytes);
            expect(doc.playerObject).not.toBeNull();
            const { entry, base } = cellTable(doc.save);
            expect(playerRegion(entry.data, base)).toBe(region);
            expect(doc.build().bytes).toEqual(bytes);
            const other = region === 'pal' ? 'usa' : 'pal';
            const converted = convertEnglishSave(doc.save, other);
            for (const input of [bytes, converted]) {
                const copy = SaveDocument.open(input);
                const amount = copy.value('stat.gold') === 777 ? 778 : 777;
                new CommandStack(copy).run(new SetFieldCommand('stat.gold', amount));
                expect(SaveDocument.open(copy.build().bytes).value('stat.gold')).toBe(amount);
            }
            const back = convertEnglishSave(parseSave(converted), region);
            expect(cellTable(parseSave(back)).entry.data).toEqual(entry.data);
        },
        30000,
    );
}
