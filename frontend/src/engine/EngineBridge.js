export const ENGINE_THINK_TIME_MS = 1500;

let worker = null;
let nextId = 1;
const pending = new Map();

const ensureWorker = () => {
    if (!worker) {
        worker = new Worker('/engine/engineWorker.js');
        worker.onmessage = (e) => {
            const { id, ok, out, error } = e.data;
            const entry = pending.get(id);
            if (!entry) return;
            pending.delete(id);
            if (ok) {
                entry.resolve(out);
            } else {
                entry.reject(new Error(error || 'Engine worker error'));
            }
        };
        worker.onerror = (err) => {
            const error = new Error(err?.message || 'Engine worker crashed');
            for (const entry of pending.values()) {
                entry.reject(error);
            }
            pending.clear();
            worker = null;
        };
    }
    return worker;
};

/**
 * Initializes the engine Web Worker.
 */
export const initEngine = async () => {
    return ensureWorker();
};

/**
 * Calls the C WASM engine via Web Worker to get the best move.
 * @param {string} startFen - Starting FEN (or current FEN when moves is empty).
 * @param {string} moves - Space-separated UCI move list played since startFen.
 * @param {{ timeMs?: number, maxDepth?: number }} [options]
 * @returns {Promise<{
 *   fromRow: number,
 *   fromCol: number,
 *   toRow: number,
 *   toCol: number,
 *   promotion: string | undefined,
 *   score: number,
 *   depth: number,
 *   nodes: number
 * }>}
 */
export const getBestMove = async (
    startFen,
    moves = '',
    { timeMs = ENGINE_THINK_TIME_MS, maxDepth = 64 } = {}
) => {
    const w = ensureWorker();
    const id = nextId++;

    const raw = await new Promise((resolve, reject) => {
        pending.set(id, { resolve, reject });
        w.postMessage({ id, startFen, moves, timeMs, maxDepth });
    });

    const parts = raw.split(',');
    const fromRow = Number(parts[0]);
    const fromCol = Number(parts[1]);
    const toRow = Number(parts[2]);
    const toCol = Number(parts[3]);
    const promo = parts[4];
    const score = Number(parts[5]);
    const depth = Number(parts[6]);
    const nodes = Number(parts[7]);

    return {
        fromRow,
        fromCol,
        toRow,
        toCol,
        promotion: promo && promo !== '-' ? promo : undefined,
        score,
        depth,
        nodes,
    };
};
