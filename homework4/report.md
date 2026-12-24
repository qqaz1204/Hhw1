# 41343123

## 解題說明

本作業要求以 C++ 實作稀疏矩陣類別 `Matrix`，採用**雙環狀鏈結串列（Two Circular Linked Lists）**表示法，將非零元素同時串接為「列優先環狀串列」與「行優先環狀串列」，並結合**可用空間串列（Available Space List）**回收與重用節點，完成矩陣的輸入、輸出、複製、賦值、解構、加法、減法、乘法與轉置等完整運算。

### 1. 節點與雙環狀串列結構設計
* **節點欄位**：每個非零項節點包含 `row`（列索引）、`col`（行索引）、`value`（元素數值），以及兩個指標欄位 `rowLink`（或 `right`，連結同列或依列優先順序的下一非零項）與 `colLink`（或 `down`，連結同行或依行優先順序的下一非零項）。
* **共用 Header Node 與維度節點**：
  * **列串列（Row List）**：將所有非零項依「列遞增、同列內行遞增」串成環狀串列（透過 `rowLink`）。
  * **行串列（Column List）**：將所有非零項依「行遞增、同行內列遞增」串成環狀串列（透過 `colLink`）。
  * **共用標頭節點（`headNode`）**：列串列與行串列共用同一個 `headNode` 作為起終點哨兵；另外使用維度資訊（或維度節點 `rows`, `cols`）紀錄矩陣大小，當矩陣為零矩陣時，`headNode` 的兩個指標皆指回自身。

### 2. Available Space List（可用空間串列）機制
* **節點回收與重用**：維護靜態指標 `avail` 串接已回收但尚未歸還作業系統的節點，提供 `GetNode` 取得節點與 `RetNode` 歸還節點。
* **減少動態配置開銷**：在矩陣加減乘、轉置與解構子 `~Matrix()` 執行時，優先從 `avail` 取出或歸還節點，降低頻繁呼叫 `new` / `delete` 的效能負擔。

### 3. `Matrix` 類別核心介面說明
* **建構、複製與解構**：
  * `Matrix()`：預設建構子，初始化空稀疏矩陣（維度為 $0 \times 0$）。
  * `Matrix(const Matrix& a)`：複製建構子，深層複製稀疏矩陣 `a`。
  * `const Matrix& operator=(const Matrix& a) const`（實作上回傳支援指定操作的參考）：複製指定運算子，清除原節點並深層複製 `a`。
  * `~Matrix()`：解構子，將 `*this` 的所有節點歸還至 Available Space List。
* **I/O 運算子多載**：
  * `friend istream& operator>>(istream& is, Matrix& m)`：讀入矩陣維度 `(rows, cols)` 與若干筆三元組 `(row, col, value)`（依列遞增、同列內行遞增），建立雙環狀鏈結串列。
  * `friend ostream& operator<<(ostream& os, const Matrix& m)`：依「列遞增、同列內行遞增」順序輸出所有非零項。
* **矩陣算術與轉置運算**：
  * `Matrix operator+(const Matrix& b) const`：回傳 `*this + b`。
  * `Matrix operator-(const Matrix& b) const`：回傳 `*this - b`。
  * `Matrix operator*(const Matrix& b) const`：回傳 `*this * b`。
  * `Matrix Transpose() const`：回傳 `*this` 的轉置矩陣。

## 解題策略

一個 $R \times C$ 的稀疏矩陣若包含 $t$ 個非零元素，其外部輸入表示法為：第一行提供矩陣維度 `rows cols`，後續每行提供一個三元組 `(row, col, value)`，且依「列遞增、同列內行遞增」排序。

### 1. 雙環狀串列與插入策略
* **共用標頭設計**：建立 `headNode` 作為雙環狀串列的共同起終點，同時維護 `rowLink`（列優先環狀串列）與 `colLink`（行優先環狀串列），並儲存矩陣維度 `rows` 與 `cols`。
* **有序插入（`InsertTerm`）**：新增非零項 `(r, c, v)` 時：
  1. 在 `rowLink` 串列中，依 `(r, c)` 遞增順序尋找插入位置；若該位置已存在相同 `(r, c)`，則直接累加數值（若累加後為 `0` 則同時自兩條環狀串列中移除並歸還節點）。
  2. 若為新節點，同時在 `colLink` 串列中依 `(c, r)` 遞增順序插入該節點，確保兩條串列始終保持同步。

### 2. 加法（`operator+`）與減法（`operator-`）策略
* **雙指標線性合併**：利用 `rowLink` 串列皆已按 `(row, col)` 嚴格遞增排序的特性，以兩個指標 `aCurr` 與 `bCurr` 同步掃描 `*this` 與 `b`：
  * 若 `(a.row, a.col) == (b.row, b.col)`：數值相加（或相減），結果非零才加入結果矩陣，兩指標同時前進。
  * 若 `a` 的位置較小：直接複製 `a` 並前進 `aCurr`。
  * 若 `b` 的位置較小：直接複製 `b`（減法時取 `-b.value`）並前進 `bCurr`。
* 掃描完畢後，將剩餘未處理完的節點依序補入結果矩陣。

### 3. 乘法（`operator*`）與轉置（`Transpose`）策略
* **乘法（`operator*`）**：當 `*this` 的行數等於 `b` 的列數時，走訪 `a` 的每個非零項 `(r_a, k_a, v_a)` 與 `b` 的每個非零項 `(k_b, c_b, v_b)`；若 `k_a == k_b`，則將乘積 `(r_a, c_b, v_a * v_b)` 累加插入結果矩陣中，最終自動合併同位置元素並過濾為 `0` 的項次。
* **轉置（`Transpose`）**：走訪 `*this` 的 `colLink`（行優先環狀串列），其順序本身就是轉置後的「列優先順序」；將每個節點的行列互換為 `(col, row, value)` 後直接插入新矩陣即可完成轉置。

### 4. Available Space List 與複製控制策略
* 所有建立與刪除節點的操作皆透過 `GetNode` 與 `RetNode` 管理靜態 `avail` 串列；在複製建構子與 `operator=` 中則逐一深層複製節點，避免多物件共用指標造成記憶體錯誤。

---

## 程式實作

```cpp
#include <iostream>
#include <stdexcept>

using namespace std;

// 稀疏矩陣節點結構
struct MatrixNode {
    int row;
    int col;
    int value;
    MatrixNode *rowLink; // 列優先環狀串列指標（依 row, col 遞增）
    MatrixNode *colLink; // 行優先環狀串列指標（依 col, row 遞增）

    MatrixNode(int r = 0, int c = 0, int v = 0, MatrixNode *rl = nullptr, MatrixNode *cl = nullptr)
        : row(r), col(c), value(v), rowLink(rl), colLink(cl) {}
};

class Matrix {
private:
    MatrixNode *headNode;    // 列與行環狀串列共用的 header node
    int rows;                // 矩陣列數
    int cols;                // 矩陣行數
    static MatrixNode *avail;// Available Space List（可用空間串列）

    // 從 Available Space List 取得節點
    static MatrixNode *GetNode(int r = 0, int c = 0, int v = 0) {
        MatrixNode *node;
        if (avail != nullptr) {
            node = avail;
            avail = avail->rowLink;
        } else {
            node = new MatrixNode;
        }
        node->row = r;
        node->col = c;
        node->value = v;
        node->rowLink = nullptr;
        node->colLink = nullptr;
        return node;
    }

    // 將單一節點歸還至 Available Space List
    static void RetNode(MatrixNode *node) {
        if (node == nullptr) return;
        node->rowLink = avail;
        node->colLink = nullptr;
        avail = node;
    }

    // 清空所有非零節點並歸還至 avail（保留 headNode）
    void ClearTerms() {
        if (headNode == nullptr) return;
        MatrixNode *curr = headNode->rowLink;
        while (curr != headNode) {
            MatrixNode *nextNode = curr->rowLink;
            RetNode(curr);
            curr = nextNode;
        }
        headNode->rowLink = headNode;
        headNode->colLink = headNode;
    }

    // 比較兩位置在列優先順序下的大小（-1: <, 0: ==, 1: >）
    static int CompareRowMajor(int r1, int c1, int r2, int c2) {
        if (r1 != r2) return (r1 < r2) ? -1 : 1;
        if (c1 != c2) return (c1 < c2) ? -1 : 1;
        return 0;
    }

    // 比較兩位置在行優先順序下的大小（-1: <, 0: ==, 1: >）
    static int CompareColMajor(int r1, int c1, int r2, int c2) {
        if (c1 != c2) return (c1 < c2) ? -1 : 1;
        if (r1 != r2) return (r1 < r2) ? -1 : 1;
        return 0;
    }

    // 插入或累加單一非零項至雙環狀串列
    void InsertOrAddTerm(int r, int c, int v) {
        if (v == 0) return;

        // 1. 在 rowLink 串列中尋找位置
        MatrixNode *rPrev = headNode;
        MatrixNode *rCurr = headNode->rowLink;
        while (rCurr != headNode && CompareRowMajor(rCurr->row, rCurr->col, r, c) < 0) {
            rPrev = rCurr;
            rCurr = rCurr->rowLink;
        }

        // 若位置已存在，累加數值；若歸零則從雙串列移除並回收
        if (rCurr != headNode && rCurr->row == r && rCurr->col == c) {
            rCurr->value += v;
            if (rCurr->value == 0) {
                rPrev->rowLink = rCurr->rowLink;

                MatrixNode *cPrev = headNode;
                MatrixNode *cCurr = headNode->colLink;
                while (cCurr != headNode && cCurr != rCurr) {
                    cPrev = cCurr;
                    cCurr = cCurr->colLink;
                }
                if (cCurr == rCurr) {
                    cPrev->colLink = cCurr->colLink;
                }
                RetNode(rCurr);
            }
            return;
        }

        // 2. 建立新節點並插入 rowLink 串列
        MatrixNode *newNode = GetNode(r, c, v);
        newNode->rowLink = rCurr;
        rPrev->rowLink = newNode;

        // 3. 在 colLink 串列中尋找位置並插入
        MatrixNode *cPrev = headNode;
        MatrixNode *cCurr = headNode->colLink;
        while (cCurr != headNode && CompareColMajor(cCurr->row, cCurr->col, r, c) < 0) {
            cPrev = cCurr;
            cCurr = cCurr->colLink;
        }
        newNode->colLink = cCurr;
        cPrev->colLink = newNode;
    }

    void InitEmpty(int r = 0, int c = 0) {
        rows = r;
        cols = c;
        headNode = GetNode(-1, -1, 0);
        headNode->rowLink = headNode;
        headNode->colLink = headNode;
    }

public:
    // 預設建構子
    Matrix() {
        InitEmpty(0, 0);
    }

    // (c) Copy Constructor
    Matrix(const Matrix &a) {
        InitEmpty(a.rows, a.cols);
        for (MatrixNode *curr = a.headNode->rowLink; curr != a.headNode; curr = curr->rowLink) {
            InsertOrAddTerm(curr->row, curr->col, curr->value);
        }
    }

    // (d) Assignment Operator
    Matrix &operator=(const Matrix &a) {
        if (this == &a) return *this;
        ClearTerms();
        rows = a.rows;
        cols = a.cols;
        for (MatrixNode *curr = a.headNode->rowLink; curr != a.headNode; curr = curr->rowLink) {
            InsertOrAddTerm(curr->row, curr->col, curr->value);
        }
        return *this;
    }

    // (e) Destructor：將所有節點（含 headNode）歸還至 Available Space List
    ~Matrix() {
        if (headNode != nullptr) {
            ClearTerms();
            RetNode(headNode);
            headNode = nullptr;
        }
    }

    // 釋放目前所有可用空間節點
    static void ClearAvail() {
        while (avail != nullptr) {
            MatrixNode *temp = avail;
            avail = avail->rowLink;
            delete temp;
        }
    }

    // (f) Addition (*this + b)
    Matrix operator+(const Matrix &b) const {
        if (rows != b.rows || cols != b.cols) {
            throw invalid_argument("矩陣維度不符，無法進行加法運算");
        }
        Matrix result;
        result.rows = rows;
        result.cols = cols;

        MatrixNode *aCurr = headNode->rowLink;
        MatrixNode *bCurr = b.headNode->rowLink;

        while (aCurr != headNode && bCurr != b.headNode) {
            int cmp = CompareRowMajor(aCurr->row, aCurr->col, bCurr->row, bCurr->col);
            if (cmp == 0) {
                int sum = aCurr->value + bCurr->value;
                if (sum != 0) result.InsertOrAddTerm(aCurr->row, aCurr->col, sum);
                aCurr = aCurr->rowLink;
                bCurr = bCurr->rowLink;
            } else if (cmp < 0) {
                result.InsertOrAddTerm(aCurr->row, aCurr->col, aCurr->value);
                aCurr = aCurr->rowLink;
            } else {
                result.InsertOrAddTerm(bCurr->row, bCurr->col, bCurr->value);
                bCurr = bCurr->rowLink;
            }
        }

        while (aCurr != headNode) {
            result.InsertOrAddTerm(aCurr->row, aCurr->col, aCurr->value);
            aCurr = aCurr->rowLink;
        }
        while (bCurr != b.headNode) {
            result.InsertOrAddTerm(bCurr->row, bCurr->col, bCurr->value);
            bCurr = bCurr->rowLink;
        }
        return result;
    }

    // (g) Subtraction (*this - b)
    Matrix operator-(const Matrix &b) const {
        if (rows != b.rows || cols != b.cols) {
            throw invalid_argument("矩陣維度不符，無法進行減法運算");
        }
        Matrix result;
        result.rows = rows;
        result.cols = cols;

        MatrixNode *aCurr = headNode->rowLink;
        MatrixNode *bCurr = b.headNode->rowLink;

        while (aCurr != headNode && bCurr != b.headNode) {
            int cmp = CompareRowMajor(aCurr->row, aCurr->col, bCurr->row, bCurr->col);
            if (cmp == 0) {
                int diff = aCurr->value - bCurr->value;
                if (diff != 0) result.InsertOrAddTerm(aCurr->row, aCurr->col, diff);
                aCurr = aCurr->rowLink;
                bCurr = bCurr->rowLink;
            } else if (cmp < 0) {
                result.InsertOrAddTerm(aCurr->row, aCurr->col, aCurr->value);
                aCurr = aCurr->rowLink;
            } else {
                result.InsertOrAddTerm(bCurr->row, bCurr->col, -bCurr->value);
                bCurr = bCurr->rowLink;
            }
        }

        while (aCurr != headNode) {
            result.InsertOrAddTerm(aCurr->row, aCurr->col, aCurr->value);
            aCurr = aCurr->rowLink;
        }
        while (bCurr != b.headNode) {
            result.InsertOrAddTerm(bCurr->row, bCurr->col, -bCurr->value);
            bCurr = bCurr->rowLink;
        }
        return result;
    }

    // (h) Multiplication (*this * b)
    Matrix operator*(const Matrix &b) const {
        if (cols != b.rows) {
            throw invalid_argument("矩陣維度不符，無法進行乘法運算");
        }
        Matrix result;
        result.rows = rows;
        result.cols = b.cols;

        for (MatrixNode *aCurr = headNode->rowLink; aCurr != headNode; aCurr = aCurr->rowLink) {
            for (MatrixNode *bCurr = b.headNode->rowLink; bCurr != b.headNode; bCurr = bCurr->rowLink) {
                if (aCurr->col == bCurr->row) {
                    result.InsertOrAddTerm(aCurr->row, bCurr->col, aCurr->value * bCurr->value);
                }
            }
        }
        return result;
    }

    // (i) Transpose
    Matrix Transpose() const {
        Matrix result;
        result.rows = cols;
        result.cols = rows;

        // 沿著 colLink 走訪，其順序即為轉置後的 row-major 順序
        for (MatrixNode *curr = headNode->colLink; curr != headNode; curr = curr->colLink) {
            result.InsertOrAddTerm(curr->col, curr->row, curr->value);
        }
        return result;
    }

    // (a) Input operator
    friend istream &operator>>(istream &is, Matrix &m) {
        m.ClearTerms();
        int r = 0, c = 0, n = 0;
        if (!(is >> r >> c >> n)) return is;
        m.rows = r;
        m.cols = c;

        for (int i = 0; i < n; i++) {
            int row = 0, col = 0, val = 0;
            is >> row >> col >> val;
            if (val != 0) {
                m.InsertOrAddTerm(row, col, val);
            }
        }
        return is;
    }

    // (b) Output operator（依 row, col 遞增輸出）
    friend ostream &operator<<(ostream &os, const Matrix &m) {
        os << "Matrix(" << m.rows << " x " << m.cols << ")\n";
        if (m.headNode->rowLink == m.headNode) {
            os << "(zero matrix)\n";
            return os;
        }
        for (MatrixNode *curr = m.headNode->rowLink; curr != m.headNode; curr = curr->rowLink) {
            os << "(" << curr->row << ", " << curr->col << ", " << curr->value << ")\n";
        }
        return os;
    }
};

MatrixNode *Matrix::avail = nullptr;

int main() {
    Matrix A, B;
    cout << "請輸入矩陣 A（格式：rows cols n，接著 n 行 row col value）：\n";
    cin >> A;
    cout << "請輸入矩陣 B（格式：rows cols n，接著 n 行 row col value）：\n";
    cin >> B;

    cout << "\n=== 矩陣 A ===\n" << A;
    cout << "\n=== 矩陣 B ===\n" << B;

    Matrix A_T = A.Transpose();
    cout << "\n=== A 的轉置 (Transpose) ===\n" << A_T;

    if (true) {
        try {
            cout << "\n=== A + B ===\n" << (A + B);
            cout << "\n=== A - B ===\n" << (A - B);
        } catch (const exception &e) {
            cout << e.what() << endl;
        }

        try {
            cout << "\n=== A * B ===\n" << (A * B);
        } catch (const exception &e) {
            cout << e.what() << endl;
        }
    }

    Matrix::ClearAvail();
    return 0;
}
```
