import { encodePng } from './cover.ts';

type Point = readonly [x: number, y: number];
type RGB = readonly [red: number, green: number, blue: number];

interface CrystalDesign {
    tilt: number;
    outline: readonly Point[];
    ridge: Point;
    facets: readonly [string, string, string, string, ...string[]];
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
} as const satisfies Record<string, CrystalDesign>;

type Element = keyof typeof designs | 'lightning';
type Paint = (points: readonly Point[], top: string, bottom?: string) => void;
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

function paintLightning(paint: Paint): void {
    // The Lightning Crystal is a silver blade with two side points and violet visible through its angular setting.
    paint([[0, -50], [7, -34], [10, -20], [12, -11], [10, 6], [24, 3], [8, 19], [5, 28], [18, 29],
        [5, 36], [0, 42], [-6, 34], [-4, 16], [-13, -1], [-12, -18], [-7, -34]], '9aa7b4', '30353d');
    paint([[0, -50], [7, -34], [10, -20], [1, -24]], 'f8fbff', '98adb9');
    paint([[0, -50], [1, -24], [-9, -21], [-7, -34]], '637485', 'dae4e9');
    paint([[-9, -22], [1, -27], [11, -19], [12, -9], [4, 7], [-7, 5], [-13, -1], [-12, -18]], 'eef5ff', '626e83');
    paint([[-9, -18], [0, -23], [8, -18], [8, -8], [2, 2], [-6, 0], [-9, -5]], 'b9b4df', '58517d');
    paint([[-9, -18], [0, -23], [8, -18], [-1, -13], [-9, -5]], 'e4d7fa', '777da6');
    paint([[-1, -13], [8, -18], [8, -8], [2, 2], [-6, 0]], '9585bb', '433a60');
    paint([[-13, -1], [-6, 1], [3, 7], [10, 6], [6, 12], [-2, 12]], 'eff4f7', '6b7683');
    paint([[6, 9], [24, 3], [8, 19], [4, 16]], 'fbfdff', '818d9a');
    paint([[6, 10], [24, 3], [10, 12], [5, 16]], 'f4f6ff', 'a1b1bd');
    paint([[-2, 11], [5, 14], [4, 28], [-1, 32], [-4, 23]], 'c3d1d9', '5a6872');
    paint([[-1, 30], [18, 29], [5, 36], [0, 42], [-6, 34]], 'eaf2f6', '77808c');
    paint([[-1, 30], [18, 29], [5, 33], [0, 39]], 'f9fcff', 'bfcbd4');
}

function renderCrystal(element: Element): Uint8Array {
    const source = new Uint8Array(canvas * canvas * 4);
    const upright = element === 'lightning';
    const tilt = upright ? 0 : designs[element].tilt;
    const angle = (tilt * Math.PI) / 180;
    const cos = Math.cos(angle), sin = Math.sin(angle);
    const scale = canvas / (upright ? 104 : 88);
    const centerX = canvas / 2 - (upright ? 4 * scale : 0);
    const transform = ([x, y]: Point): Point => [
        centerX + (x * cos - (y + 4) * sin) * scale,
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

    if (element === 'lightning') paintLightning(paint);
    else paintMountedCrystal(paint, designs[element]);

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

function paintMountedCrystal(paint: Paint, { outline, ridge, facets, specular, mount: [shadow, metal, edge] }: CrystalDesign) {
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
    const [tipX, tipY] = outline[0]!;
    paint([outline.at(-1)!, [tipX, tipY], [tipX + 4, tipY + 4], ridge], specular, facets[0]);
    paint([ridge, [ridge[0] + 5, ridge[1] - 2], [ridge[0] + 10, ridge[1] - 9]], specular, facets[1]);
    paint([[-13, -23], [-4, -16], [4, -16], [13, -24], [9, -13], [3, -8], [-5, -8], [-10, -13]], edge, shadow);
    paint([[-13, -23], [-4, -16], [4, -16], [13, -24], [8, -16], [3, -13], [-5, -13]], edge, metal);
    paint([[-6, -11], [6, -13], [5, -8], [-5, -6]], edge, shadow);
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
