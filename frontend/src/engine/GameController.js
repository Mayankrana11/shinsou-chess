import { getBestMove } from './EngineBridge';

export const useChessGame = (gameInstance) => {
    const handleEngineTurn = async (onMoveExecuted) => {
        try {
            const hist = gameInstance.history ? gameInstance.history({ verbose: true }) : [];
            const startFen = hist.length ? hist[0].before : gameInstance.fen();
            const moves = hist.map((m) => m.lan).join(' ');
            const bestMove = await getBestMove(startFen, moves);

            if (bestMove.fromRow < 0) {
                throw new Error('Engine returned no legal move');
            }

            // Convert coordinates (0-7) to UCI notation (e.g., e2e4 or e7e8q)
            const moveNotation = coordsToNotation(bestMove);
            onMoveExecuted(moveNotation);
        } catch (error) {
            console.error("Engine Error:", error);
        }
    };

    const coordsToNotation = (move) => {
        const files = ['a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'];
        // C engine uses 0-7 rows (0=top, 7=bottom), chess.js uses 1-8
        const fromFile = files[move.fromCol];
        const fromRank = 8 - move.fromRow;
        const toFile = files[move.toCol];
        const toRank = 8 - move.toRow;
        return `${fromFile}${fromRank}${toFile}${toRank}${move.promotion || ''}`;
    };

    return {
        handleEngineTurn,
        coordsToNotation
    };
};
