import { encodePng } from './cover.ts';

type Point = readonly [x: number, y: number];
type RGB = readonly [red: number, green: number, blue: number];

interface CrystalDesign {
    tilt: number;
    outline: readonly Point[];
    ridge: Point;
    facets: readonly string[];
    specular: string;
    mount: readonly [shadow: string, metal: string, edge: string];
}

const designs = {
    fire: {
        tilt: -39,
        outline: [[-1, -48], [14, -39], [17, -23], [5, -12], [-9, -16], [-15, -32]],
        ridge: [-3, -32],
        facets: ['ffd18b', 'ec4c25', '7d170d', 'ffa025', 'b92514', 'ff6931'],
        specular: 'fff2b8',
        mount: ['412016', 'ab622a', 'ffe295'],
    },
    ice: {
        tilt: 39,
        outline: [[-7, -48], [9, -47], [17, -36], [14, -24], [3, -14], [-12, -20], [-18, -33]],
        ridge: [-1, -32],
        facets: ['dbfaff', '65d5ff', '2b87b9', '153863', '327dc7', '70b3ee', '8ff0ff'],
        specular: 'f2ffff',
        mount: ['202934', '7d9dae', 'e5f4ea'],
    },
    lightning: {
        tilt: -38,
        outline: [[0, -47], [10, -35], [13, -22], [1, -11], [-11, -21], [-10, -35]],
        ridge: [-2, -28],
        facets: ['f6dcff', 'bd6fef', '53317c', '943ace', 'df7cff', '9a56dd'],
        specular: 'fff0ff',
        mount: ['2d263c', '80758e', 'f5eaff'],
    },
} as const satisfies Record<string, CrystalDesign>;

type Element = keyof typeof designs;
const elements = new Map<string, Element>([
    ['Fire Crystal', 'fire'],
    ['FIRE!', 'fire'],
    ['Ice Crystal', 'ice'],
    ['Lightning Crystal', 'lightning'],
]);

const iconSize = 192;
const samples = 2;
const canvas = iconSize * samples;

function rgb(hex: string): RGB {
    const word = Number.parseInt(hex, 16);
    return [word >> 16, (word >> 8) & 255, word & 255];
}

function renderCrystal(element: Element): Uint8Array {
    const { tilt, outline, ridge, facets, specular, mount: [shadow, metal, edge] } = designs[element];
    const source = new Uint8Array(canvas * canvas * 4);
    const angle = (tilt * Math.PI) / 180;
    const cos = Math.cos(angle), sin = Math.sin(angle);
    const scale = canvas / 88;
    const transform = ([x, y]: Point): Point => [
        canvas / 2 + (x * cos - (y + 4) * sin) * scale,
        canvas / 2 + (x * sin + (y + 4) * cos) * scale,
    ];

    function paint(points: readonly Point[], top: string, bottom = top): void {
        const p = points.map(transform);
        const minX = Math.max(0, Math.floor(Math.min(...p.map(([x]) => x))));
        const maxX = Math.min(canvas, Math.ceil(Math.max(...p.map(([x]) => x))));
        const minY = Math.max(0, Math.floor(Math.min(...p.map(([, y]) => y))));
        const maxY = Math.min(canvas, Math.ceil(Math.max(...p.map(([, y]) => y))));
        const light = rgb(top), dark = rgb(bottom);
        for (let y = minY; y < maxY; y++) {
            const t = (y + 0.5 - minY) / (maxY - minY);
            const color = light.map((v, c) => Math.round(v + (dark[c]! - v) * t));
            const intersections: number[] = [];
            for (const [i, [ax, ay]] of p.entries()) {
                const [bx, by] = p[(i + 1) % p.length]!;
                if ((ay > y + 0.5) !== (by > y + 0.5)) intersections.push(ax + ((bx - ax) * (y + 0.5 - ay)) / (by - ay));
            }
            intersections.sort((a, b) => a - b);
            for (let i = 0; i + 1 < intersections.length; i += 2) {
                const first = Math.max(minX, Math.ceil(intersections[i]! - 0.5));
                const last = Math.min(maxX, Math.ceil(intersections[i + 1]! - 0.5));
                for (let x = first; x < last; x++) {
                    const offset = (y * canvas + x) * 4;
                    source[offset] = color[0]!;
                    source[offset + 1] = color[1]!;
                    source[offset + 2] = color[2]!;
                    source[offset + 3] = 255;
                }
            }
        }
    }

    // The wide crystal face stays legible in a quick slot. The bevel and handle carry the detail at inventory scale.
    paint([[-5, -19], [6, -19], [4, 25], [7, 31], [0, 42], [-6, 34], [-3, 24]], metal, shadow);
    paint([[-4, -18], [1, -18], [1, 27], [-2, 30]], edge, metal);
    paint([[-6, 27], [4, 25], [7, 31], [0, 42], [-6, 34]], metal, shadow);
    paint([[-6, 30], [0, 28], [2, 32], [0, 40]], edge, metal);
    for (let y = -4; y <= 22; y += 5) {
        paint([[-4, y], [5, y - 2], [5, y + 2], [-4, y + 4]], shadow, metal);
        paint([[-4, y], [5, y - 2], [3, y], [-4, y + 1.5]], edge, metal);
    }

    paint(outline, facets[0], facets[3]);
    for (const [i, point] of outline.entries()) {
        const next = outline[(i + 1) % outline.length]!;
        paint([point, next, ridge], facets[i]!, facets[(i + 1) % facets.length]!);
    }
    const [tipX, tipY] = outline[0];
    paint([outline.at(-1)!, [tipX, tipY], [tipX + 4, tipY + 4], ridge], specular, facets[0]);
    paint([ridge, [ridge[0] + 5, ridge[1] - 2], [ridge[0] + 10, ridge[1] - 9]], specular, facets[1]);
    paint([[-13, -23], [-4, -16], [4, -16], [13, -24], [9, -13], [3, -8], [-5, -8], [-10, -13]], edge, shadow);
    paint([[-13, -23], [-4, -16], [4, -16], [13, -24], [8, -16], [3, -13], [-5, -13]], edge, metal);
    paint([[-6, -11], [6, -13], [5, -8], [-5, -6]], edge, shadow);

    // Average only covered colors so the transparent border cannot create a dark fringe.
    const pixels = new Uint8Array(iconSize * iconSize * 4);
    for (let y = 0; y < iconSize; y++) {
        for (let x = 0; x < iconSize; x++) {
            const sum = [0, 0, 0, 0];
            for (let dy = 0; dy < samples; dy++) {
                for (let dx = 0; dx < samples; dx++) {
                    const offset = ((y * samples + dy) * canvas + x * samples + dx) * 4;
                    for (let c = 0; c < 4; c++) sum[c] = sum[c]! + source[offset + c]!;
                }
            }
            const offset = (y * iconSize + x) * 4;
            const covered = sum[3]! / 255;
            if (!covered) continue;
            for (let c = 0; c < 3; c++) pixels[offset + c] = Math.round(sum[c]! / covered);
            pixels[offset + 3] = Math.round(sum[3]! / (samples * samples));
        }
    }
    return encodePng(iconSize, iconSize, pixels, 4);
}

export function ootfCrystalIcons(
    classes: readonly { name: string; file: string; classId: number; rfl: number }[],
): Record<string, Uint8Array> {
    const rendered: Partial<Record<Element, Uint8Array>> = {};
    const files: Record<string, Uint8Array> = {};
    for (const item of classes) {
        const element = elements.get(item.name.trim());
        if (item.file !== 'RESOURES.ODB' || item.rfl !== 171 || !element) continue;
        files[`previews/ootf-crystal-${item.classId}.png`] = rendered[element] ??= renderCrystal(element);
    }
    return files;
}
