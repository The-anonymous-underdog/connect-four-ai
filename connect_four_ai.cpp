/**
 * ===========================================================================
 * Connect Four AI - Minimax & Alpha-Beta Pruning
 * ===========================================================================
 * 
 * 一个完整的 Connect Four AI 平台，用于演示和评估不同的 AI 算法。
 * 
 * 功能特性:
 *   - 完整的 6x7 Connect Four 游戏引擎
 *   - 四种 AI 算法实现:
 *       • Random AI (随机选择，作为基准)
 *       • Greedy AI (贪心，仅评估深度1)
 *       • Minimax AI (可配置深度的极小化极大算法)
 *       • Alpha-Beta AI (带剪枝的极小化极大算法)
 *   - 详细的搜索统计信息
 *   - 自动化基准测试和性能比较
 *   - 人机对弈和 AI 对弈模式
 * 
 * 编译要求: C++17, 仅使用标准库
 * 
 * 编译命令 (g++):
 *   g++ -std=c++17 -O2 -o ConnectFourAI connect_four_ai.cpp
 * 
 * 作者: AI Course Project
 * 日期: 2024
 * ===========================================================================
 */

#include <iostream>      // 输入输出流
#include <iomanip>       // 格式化输出
#include <vector>        // 动态数组
#include <string>        // 字符串
#include <memory>        // 智能指针
#include <random>        // 随机数生成
#include <chrono>        // 高精度计时
#include <limits>        // 数值极限
#include <algorithm>     // 算法函数
#include <stdexcept>     // 异常处理

// ============================================================================
// 全局常量定义
// ============================================================================
const int BOARD_ROWS = 6;      // 棋盘行数
const int BOARD_COLS = 7;      // 棋盘列数
const int CONNECT_N = 4;       // 连子数 (Connect Four = 4)

// ============================================================================
// 评估函数权重常量
// ============================================================================
const int WIN_SCORE      = 1000000;   // 胜利得分
const int FOUR_SCORE     = 100000;    // 四连得分
const int THREE_SCORE    = 100;       // 三连得分
const int TWO_SCORE      = 10;        // 二连得分
const int CENTER_SCORE   = 3;         // 中心列奖励
const int OPP_THREE_SCORE = -120;     // 对手三连惩罚
const int OPP_TWO_SCORE  = -15;       // 对手二连惩罚

// ============================================================================
// 全局随机数生成器 (用于 Random AI)
// ============================================================================
std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());

// ============================================================================
// 前向声明
// ============================================================================
class Board;
class Statistics;
class AI;

// ============================================================================
// 颜色输出辅助 (可选，用于美化终端输出)
// ============================================================================
namespace Color {
    const std::string RED     = "";
    const std::string YELLOW  = "";
    const std::string GREEN   = "";
    const std::string CYAN    = "";
    const std::string RESET   = "";
    const std::string BOLD    = "";
    
    // 如果终端不支持 ANSI 颜色，可以返回空字符串
    std::string red()    { return RED; }
    std::string yellow() { return YELLOW; }
    std::string green()  { return GREEN; }
    std::string cyan()   { return CYAN; }
    std::string reset()  { return RESET; }
    std::string bold()   { return BOLD; }
}

// ============================================================================
// 棋盘类 (Board)
// ============================================================================
/**
 * @brief Connect Four 棋盘类
 * 
 * 封装了游戏的所有状态和规则逻辑。
 * 使用二维数组存储棋盘状态，支持移动、撤销、克隆等操作。
 */
class Board {
private:
    int grid[BOARD_ROWS][BOARD_COLS];  // 棋盘网格，0=空, 1=玩家1(X), 2=玩家2(O)
    int moveHistory[BOARD_ROWS * BOARD_COLS]; // 移动历史记录 (存储列号)
    int moveCount;                     // 当前已下棋子数
    int lastMoveRow;                   // 上一次移动的行
    int lastMoveCol;                   // 上一次移动的列

public:
    /**
     * @brief 构造函数，初始化空棋盘
     */
    Board() {
        reset();
    }

    /**
     * @brief 重置棋盘到初始状态
     */
    void reset() {
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                grid[r][c] = 0;
            }
        }
        moveCount = 0;
        lastMoveRow = -1;
        lastMoveCol = -1;
    }

    /**
     * @brief 获取指定位置的棋子
     * @param row 行索引 (0-5)
     * @param col 列索引 (0-6)
     * @return 0=空, 1=玩家1, 2=玩家2
     */
    int getCell(int row, int col) const {
        if (row < 0 || row >= BOARD_ROWS || col < 0 || col >= BOARD_COLS) {
            throw std::out_of_range("Board::getCell() - Index out of range");
        }
        return grid[row][col];
    }

    /**
     * @brief 在指定列落子
     * @param col 列索引 (0-6)
     * @param player 玩家编号 (1 或 2)
     * @return true=成功, false=列已满或无效
     */
    bool makeMove(int col, int player) {
        // 检查列索引是否有效
        if (col < 0 || col >= BOARD_COLS) {
            return false;
        }
        // 从底部向上查找第一个空位
        for (int r = BOARD_ROWS - 1; r >= 0; --r) {
            if (grid[r][col] == 0) {
                grid[r][col] = player;
                moveHistory[moveCount] = col;
                lastMoveRow = r;
                lastMoveCol = col;
                moveCount++;
                return true;
            }
        }
        return false; // 该列已满
    }

    /**
     * @brief 撤销上一步移动
     * 注意: 仅支持撤销最近一步，用于搜索过程中的回溯
     */
    void undoMove() {
        if (moveCount > 0) {
            moveCount--;
            int col = moveHistory[moveCount];
            // 从顶部向下查找该列最顶部的棋子
            for (int r = 0; r < BOARD_ROWS; ++r) {
                if (grid[r][col] != 0) {
                    grid[r][col] = 0;
                    break;
                }
            }
        }
    }

    /**
     * @brief 检查某列是否可以落子
     * @param col 列索引
     * @return true=可以落子, false=列已满或无效
     */
    bool isValidMove(int col) const {
        if (col < 0 || col >= BOARD_COLS) {
            return false;
        }
        return grid[0][col] == 0; // 列顶部为空则该列未满
    }

    /**
     * @brief 获取所有合法移动的列
     * @return 合法列索引的向量
     */
    std::vector<int> getValidMoves() const {
        std::vector<int> moves;
        // 优先搜索中心列 (启发式排序可提高剪枝效率)
        // 中心优先顺序: 3,2,4,1,5,0,6
        int order[] = {3, 2, 4, 1, 5, 0, 6};
        for (int c : order) {
            if (grid[0][c] == 0) {
                moves.push_back(c);
            }
        }
        return moves;
    }

    /**
     * @brief 检测是否有玩家获胜
     * @return 0=无人获胜, 1=玩家1获胜, 2=玩家2获胜
     */
    int checkWin() const {
        // 水平方向检测 (四个连续的相同棋子)
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
                int val = grid[r][c];
                if (val != 0 &&
                    val == grid[r][c+1] &&
                    val == grid[r][c+2] &&
                    val == grid[r][c+3]) {
                    return val;
                }
            }
        }

        // 垂直方向检测
        for (int c = 0; c < BOARD_COLS; ++c) {
            for (int r = 0; r <= BOARD_ROWS - CONNECT_N; ++r) {
                int val = grid[r][c];
                if (val != 0 &&
                    val == grid[r+1][c] &&
                    val == grid[r+2][c] &&
                    val == grid[r+3][c]) {
                    return val;
                }
            }
        }

        // 对角线 (左上到右下) 检测
        for (int r = 0; r <= BOARD_ROWS - CONNECT_N; ++r) {
            for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
                int val = grid[r][c];
                if (val != 0 &&
                    val == grid[r+1][c+1] &&
                    val == grid[r+2][c+2] &&
                    val == grid[r+3][c+3]) {
                    return val;
                }
            }
        }

        // 对角线 (右上到左下) 检测
        for (int r = CONNECT_N - 1; r < BOARD_ROWS; ++r) {
            for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
                int val = grid[r][c];
                if (val != 0 &&
                    val == grid[r-1][c+1] &&
                    val == grid[r-2][c+2] &&
                    val == grid[r-3][c+3]) {
                    return val;
                }
            }
        }

        return 0; // 无人获胜
    }

    /**
     * @brief 检测是否为平局
     * @return true=平局 (棋盘已满且无人获胜)
     */
    bool isDraw() const {
        if (checkWin() != 0) {
            return false;
        }
        return moveCount == BOARD_ROWS * BOARD_COLS;
    }

    /**
     * @brief 游戏是否结束
     * @return true=游戏结束 (有人获胜或平局)
     */
    bool isGameOver() const {
        return checkWin() != 0 || isDraw();
    }

    /**
     * @brief 创建棋盘的深拷贝
     * @return 新的棋盘对象，状态与当前棋盘相同
     */
    Board clone() const {
        Board copy;
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                copy.grid[r][c] = grid[r][c];
            }
        }
        copy.moveCount = moveCount;
        for (int i = 0; i < moveCount; ++i) {
            copy.moveHistory[i] = moveHistory[i];
        }
        copy.lastMoveRow = lastMoveRow;
        copy.lastMoveCol = lastMoveCol;
        return copy;
    }

    /**
     * @brief 获取已落子数
     */
    int getMoveCount() const {
        return moveCount;
    }

    /**
     * @brief 打印棋盘到控制台
     * 
     * 显示格式:
     *   1   2   3   4   5   6   7
     * | X | O |   |   |   |   |   |
     * |   | X | O |   |   |   |   |
     * ...
     */
    void print() const {
        std::cout << "\n";
        
        // 打印列号
        std::cout << "  ";
        for (int c = 0; c < BOARD_COLS; ++c) {
            std::cout << " " << Color::cyan() << (c + 1) << Color::reset() << "  ";
        }
        std::cout << "\n";

        // 打印分隔线
        std::cout << " +";
        for (int c = 0; c < BOARD_COLS; ++c) {
            std::cout << "---+";
        }
        std::cout << "\n";

        // 打印棋盘内容
        for (int r = 0; r < BOARD_ROWS; ++r) {
            std::cout << " |";
            for (int c = 0; c < BOARD_COLS; ++c) {
                char symbol;
                std::string color;
                switch (grid[r][c]) {
                    case 1:
                        symbol = 'X';
                        color = Color::red();
                        break;
                    case 2:
                        symbol = 'O';
                        color = Color::yellow();
                        break;
                    default:
                        symbol = ' ';
                        color = "";
                        break;
                }
                std::cout << " " << color << Color::bold() << symbol 
                          << Color::reset() << " |";
            }
            std::cout << "\n";
            
            // 打印行分隔线
            std::cout << " +";
            for (int c = 0; c < BOARD_COLS; ++c) {
                std::cout << "---+";
            }
            std::cout << "\n";
        }
        std::cout << "\n";
    }

    /**
     * @brief 获取对手玩家编号
     */
    static int getOpponent(int player) {
        return (player == 1) ? 2 : 1;
    }
};

// ============================================================================
// 评估函数 (Evaluation Function)
// ============================================================================
/**
 * @brief 评估一个窗口 (4个连续位置) 的得分
 * 
 * 分析一个长度为4的窗口，根据其中玩家和对手的棋子数量计算得分。
 * 
 * @param board 棋盘引用
 * @param row 窗口起始行
 * @param col 窗口起始列
 * @param dr 行方向增量
 * @param dc 列方向增量
 * @param player 当前玩家
 * @param opponent 对手玩家
 * @param score 得分引用 (会被修改)
 */
void evaluateWindow(const Board& board, int row, int col, 
                    int dr, int dc, int player, int opponent, int& score) {
    int countPlayer = 0;  // 窗口内玩家棋子数
    int countOpp = 0;     // 窗口内对手棋子数

    // 统计窗口内的棋子
    for (int i = 0; i < CONNECT_N; ++i) {
        int val = board.getCell(row + i * dr, col + i * dc);
        if (val == player) {
            countPlayer++;
        } else if (val == opponent) {
            countOpp++;
        }
    }

    // 如果窗口内同时有双方棋子，则该窗口无价值
    if (countPlayer > 0 && countOpp == 0) {
        switch (countPlayer) {
            case 4: score += FOUR_SCORE; break;
            case 3: score += THREE_SCORE; break;
            case 2: score += TWO_SCORE; break;
            default: break;
        }
    } else if (countOpp > 0 && countPlayer == 0) {
        switch (countOpp) {
            case 4: score -= FOUR_SCORE; break;
            case 3: score += OPP_THREE_SCORE; break;
            case 2: score += OPP_TWO_SCORE; break;
            default: break;
        }
    }
}

/**
 * @brief 评估整个棋盘对指定玩家的价值
 * 
 * 综合考虑:
 * 1. 所有水平、垂直、对角窗口
 * 2. 中心列控制
 * 3. 胜利/失败状态
 * 
 * @param board 棋盘引用
 * @param player 玩家编号 (1或2)
 * @return 评估分数，正数对玩家有利，负数对对手有利
 */
int evaluateBoard(const Board& board, int player) {
    // 首先检查终局状态
    int winner = board.checkWin();
    if (winner == player) {
        return WIN_SCORE;        // 玩家获胜
    }
    if (winner != 0) {
        return -WIN_SCORE;       // 对手获胜
    }
    if (board.isDraw()) {
        return 0;                // 平局
    }

    int opponent = Board::getOpponent(player);
    int score = 0;

    // 1. 评估所有水平方向的窗口
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
            evaluateWindow(board, r, c, 0, 1, player, opponent, score);
        }
    }

    // 2. 评估所有垂直方向的窗口
    for (int c = 0; c < BOARD_COLS; ++c) {
        for (int r = 0; r <= BOARD_ROWS - CONNECT_N; ++r) {
            evaluateWindow(board, r, c, 1, 0, player, opponent, score);
        }
    }

    // 3. 评估所有对角线 (左上到右下)
    for (int r = 0; r <= BOARD_ROWS - CONNECT_N; ++r) {
        for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
            evaluateWindow(board, r, c, 1, 1, player, opponent, score);
        }
    }

    // 4. 评估所有对角线 (右上到左下)
    for (int r = CONNECT_N - 1; r < BOARD_ROWS; ++r) {
        for (int c = 0; c <= BOARD_COLS - CONNECT_N; ++c) {
            evaluateWindow(board, r, c, -1, 1, player, opponent, score);
        }
    }

    // 5. 中心列控制奖励 (中心列是第3列，索引为3)
    for (int r = 0; r < BOARD_ROWS; ++r) {
        int val = board.getCell(r, 3);
        if (val == player) {
            score += CENTER_SCORE;
        } else if (val == opponent) {
            score -= CENTER_SCORE;
        }
    }

    return score;
}

// ============================================================================
// 统计类 (Statistics)
// ============================================================================
/**
 * @brief 搜索统计信息类
 * 
 * 记录 Minimax/Alpha-Beta 搜索过程中的各种性能指标。
 */
class Statistics {
public:
    unsigned long long expandedNodes = 0;    // 展开的节点数
    unsigned long long leafNodes = 0;       // 叶子节点数
    unsigned long long prunedNodes = 0;     // 被剪枝的节点数
    unsigned long long evaluationCalls = 0; // 评估函数调用次数
    int maxDepthReached = 0;                // 达到的最大搜索深度
    double decisionTimeMs = 0.0;            // 决策时间 (毫秒)
    int evaluationScore = 0;                // 最终评估分数

    /**
     * @brief 重置所有统计数据
     */
    void reset() {
        expandedNodes = 0;
        leafNodes = 0;
        prunedNodes = 0;
        evaluationCalls = 0;
        maxDepthReached = 0;
        decisionTimeMs = 0.0;
        evaluationScore = 0;
    }

    /**
     * @brief 打印统计信息到控制台
     */
    void print() const {
        std::cout << Color::green() << "----------------------------------" << Color::reset() << "\n";
        std::cout << "Expanded Nodes  : " << expandedNodes << "\n";
        std::cout << "Leaf Nodes      : " << leafNodes << "\n";
        std::cout << "Pruned Nodes    : " << prunedNodes << "\n";
        std::cout << "Eval Calls      : " << evaluationCalls << "\n";
        std::cout << "Max Depth       : " << maxDepthReached << "\n";
        std::cout << "Eval Score      : " << evaluationScore << "\n";
        std::cout << "Decision Time   : " << std::fixed << std::setprecision(3) 
                  << decisionTimeMs << " ms\n";
        std::cout << Color::green() << "----------------------------------" << Color::reset() << "\n";
    }

    /**
     * @brief 更新决策时间
     */
    void setTime(std::chrono::high_resolution_clock::time_point start) {
        auto end = std::chrono::high_resolution_clock::now();
        decisionTimeMs = std::chrono::duration<double, std::milli>(end - start).count();
    }
};

// ============================================================================
// AI 抽象基类
// ============================================================================
class AI {
public:
    virtual ~AI() = default;
    virtual int getMove(const Board& board, int player, Statistics& stats) = 0;
    virtual std::string getName() const = 0;
};

// ============================================================================
// Random AI (随机AI - 基准算法)
// ============================================================================
class RandomAI : public AI {
public:
    int getMove(const Board& board, int player, Statistics& stats) override {
        (void)player; // 消除未使用参数警告
        stats.reset();
        auto start = std::chrono::high_resolution_clock::now();

        auto moves = board.getValidMoves();
        std::uniform_int_distribution<int> dist(0, moves.size() - 1);
        int chosenMove = moves[dist(rng)];

        stats.setTime(start);
        stats.expandedNodes = 1;
        stats.leafNodes = 1;
        stats.evaluationCalls = 1;
        stats.maxDepthReached = 0;
        stats.evaluationScore = 0;
        return chosenMove;
    }

    std::string getName() const override {
        return "Random";
    }
};

// ============================================================================
// Greedy AI (贪心AI)
// ============================================================================
class GreedyAI : public AI {
public:
    int getMove(const Board& board, int player, Statistics& stats) override {
        stats.reset();
        auto start = std::chrono::high_resolution_clock::now();

        auto moves = board.getValidMoves();
        int bestMove = moves[0];
        int bestScore = std::numeric_limits<int>::min();

        for (int col : moves) {
            Board temp = board.clone();
            temp.makeMove(col, player);
            int score = evaluateBoard(temp, player);
            stats.expandedNodes++;
            stats.evaluationCalls++;
            if (score > bestScore) {
                bestScore = score;
                bestMove = col;
            }
        }
        stats.leafNodes = stats.expandedNodes;
        stats.maxDepthReached = 1;
        stats.evaluationScore = bestScore;
        stats.setTime(start);
        return bestMove;
    }

    std::string getName() const override {
        return "Greedy";
    }
};

// ============================================================================
// Minimax AI (极小化极大算法)
// ============================================================================
class MinimaxAI : public AI {
private:
    int maxDepth;

    int minimax(Board& board, int depth, bool isMaximizing, 
                int player, int currentDepth, Statistics& stats) {
        stats.expandedNodes++;
        stats.maxDepthReached = std::max(stats.maxDepthReached, currentDepth);

        if (depth == 0 || board.isGameOver()) {
            stats.leafNodes++;
            stats.evaluationCalls++;
            return evaluateBoard(board, player);
        }

        std::vector<int> moves = board.getValidMoves();

        if (isMaximizing) {
            int maxScore = std::numeric_limits<int>::min();
            for (int col : moves) {
                board.makeMove(col, player);
                int score = minimax(board, depth - 1, false, player, currentDepth + 1, stats);
                board.undoMove();
                if (score > maxScore) maxScore = score;
            }
            return maxScore;
        } else {
            int minScore = std::numeric_limits<int>::max();
            int opponent = Board::getOpponent(player);
            for (int col : moves) {
                board.makeMove(col, opponent);
                int score = minimax(board, depth - 1, true, player, currentDepth + 1, stats);
                board.undoMove();
                if (score < minScore) minScore = score;
            }
            return minScore;
        }
    }

public:
    explicit MinimaxAI(int depth) : maxDepth(depth) {}

    int getMove(const Board& board, int player, Statistics& stats) override {
        stats.reset();
        auto start = std::chrono::high_resolution_clock::now();

        Board simBoard = board.clone();
        std::vector<int> moves = simBoard.getValidMoves();
        int bestMove = moves[0];
        int bestScore = std::numeric_limits<int>::min();

        for (int col : moves) {
            simBoard.makeMove(col, player);
            int score = minimax(simBoard, maxDepth - 1, false, player, 1, stats);
            simBoard.undoMove();
            if (score > bestScore) {
                bestScore = score;
                bestMove = col;
            }
        }

        stats.evaluationScore = bestScore;
        stats.setTime(start);
        return bestMove;
    }

    std::string getName() const override {
        return "Minimax(d=" + std::to_string(maxDepth) + ")";
    }
};

// ============================================================================
// Alpha-Beta AI (带剪枝的极小化极大算法)
// ============================================================================
class AlphaBetaAI : public AI {
private:
    int maxDepth;

    int alphaBeta(Board& board, int depth, int alpha, int beta,
                  bool isMaximizing, int player, int currentDepth, Statistics& stats) {
        stats.expandedNodes++;
        stats.maxDepthReached = std::max(stats.maxDepthReached, currentDepth);

        if (depth == 0 || board.isGameOver()) {
            stats.leafNodes++;
            stats.evaluationCalls++;
            return evaluateBoard(board, player);
        }

        std::vector<int> moves = board.getValidMoves();

        if (isMaximizing) {
            int maxScore = std::numeric_limits<int>::min();
            for (int col : moves) {
                board.makeMove(col, player);
                int score = alphaBeta(board, depth - 1, alpha, beta, false, player, currentDepth + 1, stats);
                board.undoMove();
                if (score > maxScore) maxScore = score;
                if (maxScore > alpha) alpha = maxScore;
                if (alpha >= beta) {
                    stats.prunedNodes++;
                    break;
                }
            }
            return maxScore;
        } else {
            int minScore = std::numeric_limits<int>::max();
            int opponent = Board::getOpponent(player);
            for (int col : moves) {
                board.makeMove(col, opponent);
                int score = alphaBeta(board, depth - 1, alpha, beta, true, player, currentDepth + 1, stats);
                board.undoMove();
                if (score < minScore) minScore = score;
                if (minScore < beta) beta = minScore;
                if (alpha >= beta) {
                    stats.prunedNodes++;
                    break;
                }
            }
            return minScore;
        }
    }

public:
    explicit AlphaBetaAI(int depth) : maxDepth(depth) {}

    int getMove(const Board& board, int player, Statistics& stats) override {
        stats.reset();
        auto start = std::chrono::high_resolution_clock::now();

        Board simBoard = board.clone();
        std::vector<int> moves = simBoard.getValidMoves();
        int bestMove = moves[0];
        int bestScore = std::numeric_limits<int>::min();

        for (int col : moves) {
            simBoard.makeMove(col, player);
            int score = alphaBeta(simBoard, maxDepth - 1,
                                 std::numeric_limits<int>::min(),
                                 std::numeric_limits<int>::max(),
                                 false, player, 1, stats);
            simBoard.undoMove();
            if (score > bestScore) {
                bestScore = score;
                bestMove = col;
            }
        }

        stats.evaluationScore = bestScore;
        stats.setTime(start);
        return bestMove;
    }

    std::string getName() const override {
        return "AlphaBeta(d=" + std::to_string(maxDepth) + ")";
    }
};

// ============================================================================
// 对局结果结构体
// ============================================================================
struct MatchResult {
    int wins = 0;
    int losses = 0;
    int draws = 0;
    int gamesPlayed = 0;
    double totalTimeMs = 0.0;
    unsigned long long totalExpandedNodes = 0;
    unsigned long long totalPrunedNodes = 0;
    unsigned long long totalEvalCalls = 0;

    double getWinRate() const {
        if (gamesPlayed == 0) return 0.0;
        return 100.0 * wins / gamesPlayed;
    }

    double getAvgTimeMs() const {
        if (gamesPlayed == 0) return 0.0;
        return totalTimeMs / gamesPlayed;
    }

    double getAvgNodes() const {
        if (gamesPlayed == 0) return 0.0;
        return static_cast<double>(totalExpandedNodes) / gamesPlayed;
    }

    double getAvgPruned() const {
        if (gamesPlayed == 0) return 0.0;
        return static_cast<double>(totalPrunedNodes) / gamesPlayed;
    }
};

// ============================================================================
// 基准测试模块 (Benchmark)
// ============================================================================
class Benchmark {
public:
    static MatchResult runMatch(AI& ai1, AI& ai2, int numGames, 
                                 bool alternateStart = true, bool verbose = false) {
        MatchResult result;
        result.gamesPlayed = numGames;

        for (int game = 0; game < numGames; ++game) {
            Board board;
            int currentPlayer = 1;
            bool ai1First = alternateStart ? (game % 2 == 0) : true;
            AI& firstPlayer = ai1First ? ai1 : ai2;
            AI& secondPlayer = ai1First ? ai2 : ai1;

            while (!board.isGameOver()) {
                AI& currentAI = (currentPlayer == 1) ? firstPlayer : secondPlayer;
                Statistics stats;
                int col = currentAI.getMove(board, currentPlayer, stats);
                board.makeMove(col, currentPlayer);

                if ((currentPlayer == 1 && ai1First) || (currentPlayer == 2 && !ai1First)) {
                    result.totalTimeMs += stats.decisionTimeMs;
                    result.totalExpandedNodes += stats.expandedNodes;
                    result.totalPrunedNodes += stats.prunedNodes;
                    result.totalEvalCalls += stats.evaluationCalls;
                }

                currentPlayer = Board::getOpponent(currentPlayer);
            }

            int winner = board.checkWin();
            if (winner == 0) {
                result.draws++;
            } else if ((winner == 1 && ai1First) || (winner == 2 && !ai1First)) {
                result.wins++;
            } else {
                result.losses++;
            }

            if (verbose) {
                std::cout << "Game " << (game + 1) << ": ";
                if (winner == 0) std::cout << "Draw\n";
                else std::cout << "Winner: " << (winner == 1 ? firstPlayer.getName() : secondPlayer.getName()) << "\n";
            }
        }
        return result;
    }

    /**
     * @brief 打印算法比较表 (已修正结构化绑定语法)
     */
    static void printComparisonTable(
        const std::vector<std::pair<std::string, MatchResult>>& results) {
        
        std::cout << "\n" << Color::bold() << Color::green();
        std::cout << std::string(85, '=') << "\n";
        std::cout << "                          ALGORITHM COMPARISON TABLE\n";
        std::cout << std::string(85, '=') << "\n";
        std::cout << Color::reset();

        std::cout << std::left << std::setw(28) << "Matchup"
                  << std::right << std::setw(10) << "Win%"
                  << std::setw(15) << "AvgTime(ms)"
                  << std::setw(15) << "AvgNodes"
                  << std::setw(15) << "AvgPruned" << "\n";
        std::cout << std::string(85, '-') << "\n";

        // 修复：不使用结构化绑定，改用 .first / .second
        for (const auto& item : results) {
            const std::string& name = item.first;
            const MatchResult& result = item.second;
            std::cout << std::left << std::setw(28) << name
                      << std::right << std::fixed
                      << std::setw(9) << std::setprecision(1) << result.getWinRate() << "%"
                      << std::setw(14) << std::setprecision(2) << result.getAvgTimeMs()
                      << std::setw(14) << std::setprecision(0) << result.getAvgNodes()
                      << std::setw(14) << result.getAvgPruned() << "\n";
        }

        std::cout << std::string(85, '=') << "\n\n";
    }

    static void runFullBenchmark(int depth, int numGames) {
        std::cout << Color::bold() << "\n=== Running Full Benchmark ===\n" << Color::reset();
        std::cout << "Search Depth: " << depth << "\n";
        std::cout << "Games per Match: " << numGames << "\n\n";

        RandomAI random;
        GreedyAI greedy;
        MinimaxAI minimax(depth);
        AlphaBetaAI alphaBeta(depth);

        std::vector<std::pair<std::string, MatchResult>> table;

        std::cout << "Running: Random vs Greedy...\n";
        auto r1 = runMatch(random, greedy, numGames);
        table.emplace_back("Random vs Greedy", r1);

        std::cout << "Running: Greedy vs Minimax...\n";
        auto r2 = runMatch(greedy, minimax, numGames);
        MatchResult r2_swapped;
        r2_swapped.wins = r2.losses;
        r2_swapped.losses = r2.wins;
        r2_swapped.draws = r2.draws;
        r2_swapped.gamesPlayed = r2.gamesPlayed;
        r2_swapped.totalTimeMs = r2.totalTimeMs;
        r2_swapped.totalExpandedNodes = r2.totalExpandedNodes;
        r2_swapped.totalPrunedNodes = r2.totalPrunedNodes;
        table.emplace_back("Minimax vs Greedy", r2_swapped);

        std::cout << "Running: Minimax vs AlphaBeta...\n";
        auto r3 = runMatch(minimax, alphaBeta, numGames);
        table.emplace_back("Minimax vs AlphaBeta", r3);

        // 不同深度对比
        std::vector<int> depths;
        if (depth >= 8) depths = {2, 4, 6, 8};
        else if (depth >= 6) depths = {2, 4, 6};
        else if (depth >= 4) depths = {2, 4};
        else depths = {2};

        std::cout << "Running: Depth comparison...\n";
        for (size_t i = 0; i + 1 < depths.size(); ++i) {
            int d1 = depths[i];
            int d2 = depths[i + 1];
            if (d1 > depth || d2 > depth) break;
            MinimaxAI m1(d1);
            MinimaxAI m2(d2);
            auto r = runMatch(m1, m2, numGames, true);
            table.emplace_back("Minimax(d" + std::to_string(d1) + 
                              ") vs Minimax(d" + std::to_string(d2) + ")", r);
        }

        printComparisonTable(table);
    }
};

// ============================================================================
// 游戏控制器 (Game Controller)
// ============================================================================
class GameController {
public:
    static void humanVsHuman() {
        Board board;
        int currentPlayer = 1;

        while (!board.isGameOver()) {
            board.print();
            std::cout << "Player " << currentPlayer 
                      << " (" << (currentPlayer == 1 ? "X" : "O") 
                      << "), enter column (1-7): ";
            
            int col;
            if (!(std::cin >> col)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid input! Please enter a number 1-7.\n";
                continue;
            }
            if (col == 0) {
                std::cout << "Game aborted.\n";
                return;
            }
            col--;

            if (!board.isValidMove(col)) {
                std::cout << "Invalid move! Column is full or out of range.\n";
                continue;
            }
            board.makeMove(col, currentPlayer);
            currentPlayer = Board::getOpponent(currentPlayer);
        }

        board.print();
        int winner = board.checkWin();
        if (winner) {
            std::cout << Color::green() << "Player " << winner << " wins!" << Color::reset() << "\n";
        } else {
            std::cout << Color::yellow() << "It's a draw!" << Color::reset() << "\n";
        }
    }

    static void humanVsAI(AI& ai, int humanPlayer = 1) {
        Board board;
        int currentPlayer = 1;
        bool isHumanTurn = (currentPlayer == humanPlayer);

        while (!board.isGameOver()) {
            board.print();
            if (isHumanTurn) {
                std::cout << "Your turn! Enter column (1-7): ";
                int col;
                if (!(std::cin >> col)) {
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    std::cout << "Invalid input!\n";
                    continue;
                }
                col--;
                if (!board.isValidMove(col)) {
                    std::cout << "Invalid move!\n";
                    continue;
                }
                board.makeMove(col, currentPlayer);
            } else {
                std::cout << "AI (" << ai.getName() << ") is thinking...\n";
                Statistics stats;
                int col = ai.getMove(board, currentPlayer, stats);
                board.makeMove(col, currentPlayer);
                std::cout << "\nAI chose column " << (col + 1) << "\n";
                std::cout << "Turn: " << board.getMoveCount() << "\n";
                std::cout << "Current Player: " 
                          << (currentPlayer == 1 ? "X (Red)" : "O (Yellow)") << "\n";
                stats.print();
            }

            currentPlayer = Board::getOpponent(currentPlayer);
            isHumanTurn = (currentPlayer == humanPlayer);
        }

        board.print();
        int winner = board.checkWin();
        if (winner == 0) {
            std::cout << Color::yellow() << "It's a draw!" << Color::reset() << "\n";
        } else if (winner == humanPlayer) {
            std::cout << Color::green() << "Congratulations! You win!" << Color::reset() << "\n";
        } else {
            std::cout << Color::red() << "AI wins!" << Color::reset() << "\n";
        }
    }

    static void aiVsAi(AI& ai1, AI& ai2, bool stepByStep = true) {
        Board board;
        int currentPlayer = 1;

        while (!board.isGameOver()) {
            board.print();
            AI& currentAI = (currentPlayer == 1) ? ai1 : ai2;
            std::cout << currentAI.getName() << " is thinking...\n";
            Statistics stats;
            int col = currentAI.getMove(board, currentPlayer, stats);
            board.makeMove(col, currentPlayer);
            std::cout << currentAI.getName() << " placed in column " << (col + 1) << "\n";
            stats.print();

            if (stepByStep) {
                std::cout << "Press Enter to continue...";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
            }
            currentPlayer = Board::getOpponent(currentPlayer);
        }

        board.print();
        int winner = board.checkWin();
        if (winner == 0) {
            std::cout << "It's a draw!\n";
        } else {
            AI& winnerAI = (winner == 1) ? ai1 : ai2;
            std::cout << winnerAI.getName() << " wins!\n";
        }
    }
};

// ============================================================================
// 辅助函数
// ============================================================================
int getIntInput(const std::string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input! Please enter a number between " 
                  << minVal << " and " << maxVal << ".\n";
    }
}

void printMenu() {
    std::cout << "\n" << Color::bold() << Color::cyan();
    std::cout << "======================================\n";
    std::cout << "        CONNECT FOUR AI PLATFORM       \n";
    std::cout << "======================================\n";
    std::cout << Color::reset();
    std::cout << " 1. Human vs Human\n";
    std::cout << " 2. Human vs Random AI\n";
    std::cout << " 3. Human vs Greedy AI\n";
    std::cout << " 4. Human vs Minimax AI\n";
    std::cout << " 5. Human vs Alpha-Beta AI\n";
    std::cout << " 6. AI vs AI (Spectator Mode)\n";
    std::cout << " 7. Benchmark Suite\n";
    std::cout << " 8. Depth Comparison Test\n";
    std::cout << " 0. Exit\n";
    std::cout << Color::bold() << Color::cyan();
    std::cout << "======================================\n";
    std::cout << Color::reset();
}

// ============================================================================
// 主函数
// ============================================================================
int main() {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << Color::bold() << Color::green();
    std::cout << "\n╔══════════════════════════════════════════════╗\n";
    std::cout << "║   Connect Four AI - Minimax & Alpha-Beta    ║\n";
    std::cout << "║        Artificial Intelligence Project       ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";
    std::cout << Color::reset();

    int choice;
    do {
        printMenu();
        choice = getIntInput("Enter your choice: ", 0, 8);

        switch (choice) {
            case 0:
                std::cout << "Goodbye!\n";
                break;
            case 1:
                GameController::humanVsHuman();
                break;
            case 2: {
                RandomAI random;
                GameController::humanVsAI(random);
                break;
            }
            case 3: {
                GreedyAI greedy;
                GameController::humanVsAI(greedy);
                break;
            }
            case 4: {
                int depth = getIntInput("Enter search depth (2-10): ", 2, 10);
                MinimaxAI minimax(depth);
                GameController::humanVsAI(minimax);
                break;
            }
            case 5: {
                int depth = getIntInput("Enter search depth (2-10): ", 2, 10);
                AlphaBetaAI alphaBeta(depth);
                GameController::humanVsAI(alphaBeta);
                break;
            }
            case 6: {
                int depth = getIntInput("Enter search depth (2-10): ", 2, 10);
                std::cout << "Select AI 1:\n1. Minimax\n2. Alpha-Beta\n";
                int ai1Choice = getIntInput("Choice: ", 1, 2);
                std::cout << "Select AI 2:\n1. Minimax\n2. Alpha-Beta\n";
                int ai2Choice = getIntInput("Choice: ", 1, 2);

                std::unique_ptr<AI> ai1, ai2;
                ai1 = (ai1Choice == 1) ? std::unique_ptr<AI>(new MinimaxAI(depth)) 
                                        : std::unique_ptr<AI>(new AlphaBetaAI(depth));
                ai2 = (ai2Choice == 1) ? std::unique_ptr<AI>(new MinimaxAI(depth)) 
                                        : std::unique_ptr<AI>(new AlphaBetaAI(depth));

                std::cout << "Step by step? (1=Yes, 0=No): ";
                bool stepByStep = getIntInput("Choice: ", 0, 1) == 1;
                GameController::aiVsAi(*ai1, *ai2, stepByStep);
                break;
            }
            case 7: {
                int depth = getIntInput("Enter search depth (2-10): ", 2, 10);
                int numGames = getIntInput("Enter number of games per match (1-100): ", 1, 100);
                Benchmark::runFullBenchmark(depth, numGames);
                break;
            }
            case 8: {
                std::cout << "Depth Comparison Test\n";
                std::cout << "This will compare Minimax at different depths.\n";
                int numGames = getIntInput("Enter number of games per match (1-50): ", 1, 50);
                std::vector<int> depths;
                std::cout << "Enter depths to compare (e.g., 2 4 6 8). Enter -1 to finish.\n";
                while (true) {
                    int d = getIntInput("Depth: ", -1, 10);
                    if (d == -1) break;
                    depths.push_back(d);
                }
                if (depths.size() < 2) {
                    std::cout << "Need at least 2 depths to compare.\n";
                    break;
                }
                std::vector<std::pair<std::string, MatchResult>> table;
                for (size_t i = 0; i + 1 < depths.size(); ++i) {
                    MinimaxAI ai1(depths[i]);
                    MinimaxAI ai2(depths[i + 1]);
                    std::cout << "Testing depth " << depths[i] << " vs depth " << depths[i + 1] << "...\n";
                    auto result = Benchmark::runMatch(ai1, ai2, numGames, true);
                    std::string label = "d=" + std::to_string(depths[i]) + " vs d=" + std::to_string(depths[i + 1]);
                    table.emplace_back(label, result);
                }
                Benchmark::printComparisonTable(table);
                break;
            }
            default:
                std::cout << "Invalid choice!\n";
        }
    } while (choice != 0);

    return 0;
}