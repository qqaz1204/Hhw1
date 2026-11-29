# 41343123

## 解題說明

本作業主要依據課程規格，以 **具標頭節點之環狀鏈結串列（Circular Linked List with Header Node）** 實作一元多項式類別 `Polynomial`，支援整數係數與非負整數指數（依指數降冪排列），並結合可用空間串列（Available Space List）回收節點，同時透過 C++ 運算子多載實現多項式的輸入、輸出與算術運算。

根據題目規範與實作架構，主要包含以下類別與模組：
- **節點與串列架構（`ChainNode` / `Chain` / `ChainIterator`）**：
  - 每個多項式節點包含 `coef`（整數係數）、`exp`（指數）與 `link`（指向下一節點的指標）[cite: 3]。
  - 搭配泛型 `ChainNode<T>`、`Chain<T>` 與 `ChainIterator<T>` 封裝鏈結串列節點、走訪迭代器與操作介面，並以 `Polynomial` 串接具 Header Node 的環狀鏈結串列[cite: 3, 4]。
- **可用空間串列（Available Space List）**：
  - 維護靜態回收節點串列 `avail`，於解構子 `~Polynomial()` 或清除節點時將節點歸還至 `avail`，於配置新節點時優先重用 `avail`，減少頻繁 `new` / `delete` 的開銷[cite: 3, 4]。
- **`Polynomial` 類別介面**：
  - **建構 / 解構與複製控制**：
    - `Polynomial()`：建立僅含 Header Node 的空環狀多項式（代表 $p(x) = 0$）[cite: 3, 4]。
    - `Polynomial(const Polynomial& a)`：複製建構子，深層複製多項式 `a`[cite: 3]。
    - `const Polynomial& operator=(const Polynomial& a) const`（實務上回傳 `Polynomial&` 或支援鏈式賦值）：將 `*this` 設為 `a` 的複本[cite: 3]。
    - `~Polynomial()`：解構子，將 `*this` 所有節點（含 Header Node）歸還至 Available Space List[cite: 3]。
  - **I/O 運算子多載**：
    - `friend istream& operator>>(istream& is, Polynomial& x)`：依外部格式 `n, c1, e1, c2, e2, ..., cn, en` 讀入多項式並建立環狀串列[cite: 3]。
    - `friend ostream& operator<<(ostream& os, Polynomial& x)`：將環狀串列轉換為外部格式輸出（並可搭配易讀顯示）[cite: 3]。
  - **算術與求值運算**：
    - `Polynomial operator+(const Polynomial& b) const`：多項式加法，回傳 `*this + b`[cite: 3]。
    - `Polynomial operator-(const Polynomial& b) const`：多項式減法，回傳 `*this - b`[cite: 3]。
    - `Polynomial operator*(const Polynomial& b) const`：多項式乘法，回傳 `*this * b`[cite: 3]。
    - `float Evaluate(float x) const`：代入浮點數 `x` 計算多項式值並回傳[cite: 3]。

## 解題策略

一元多項式可表示為數學式：
$$p(x) = c_1x^{e_1} + c_2x^{e_2} + \dots + c_nx^{e_n}$$
其中係數 $c_i$ 為整數、指數 $e_i$ 滿足嚴格遞減順序 $e_1 > e_2 > \dots > e_n$，外部輸入/輸出序列格式為 `n, c1, e1, c2, e2, ..., cn, en`（`n` 為非零項數）[cite: 3]。

- **Header Node 環狀串列設計**：
  - Header Node 的 `exp` 可設為 `-1`（哨兵節點），其 `link` 指向最高次項；最後一項的 `link` 指回 Header Node，形成環狀結構。
  - 採用 Header Node 可避免處理空串列或首節點插入/刪除時的特殊邊界判斷，使雙指標走訪與合併邏輯更一致[cite: 3, 4]。
- **Available Space List 記憶體回收策略**：
  - 宣告 `static Node* avail` 作為全域/類別共用的可用節點串列。
  - `GetNode()` 優先從 `avail` 取出節點，若 `avail == nullptr` 才呼叫 `new Node`；`RetNode(p)` 則將節點插回 `avail` 前端，不立即交還作業系統，提升重複建立與銷毀多項式的效率[cite: 3]。
- **加法 (`operator+`) 與減法 (`operator-`) 策略**：
  - 使用雙指標同步走訪 `*this` 與 `b` 的有效節點：
    - 指數相等時係數相加（或相減）；若結果不為 `0` 則建立新節點加入結果串列，兩指標皆前進。
    - 指數較大者直接複製該項至結果串列並前進該指標。
  - `operator-` 可直接將 `b` 的係數取負號後沿用相同合併邏輯（或直接相減），降低重複程式碼。
- **乘法 (`operator*`) 與求值 (`Evaluate`) 策略**：
  - `operator*` 以 `*this` 的每一項乘上 `b` 的每一項（係數相乘 `c_a * c_b`、指數相加 `e_a + e_b`），並將乘積項依降冪合併至結果多項式中（同指數係數累加，若為 `0` 則移除節點）。
  - `Evaluate(float x)` 走訪串列中每個非零項，累加 `coef * pow(x, exp)` 的計算結果[cite: 3]。

---

## 程式實作

```cpp
#include <iostream>
#include <cmath>
#include <algorithm>

using namespace std;

// 1. 泛型 ChainNode 類別
template <class T>
class ChainNode {
public:
    T data;
    ChainNode<T> *link;

    ChainNode(const T &element = T(), ChainNode<T> *next = nullptr)
        : data(element), link(next) {}
};

// 前置宣告
template <class T>
class ChainIterator;

// 2. 泛型 Chain 類別
template <class T>
class Chain {
protected:
    ChainNode<T> *first;
public:
    using iterator = ChainIterator<T>;

    Chain() : first(nullptr) {}
    virtual ~Chain() { Clear(); }

    bool IsEmpty() const { return first == nullptr; }

    void Clear() {
        while (first != nullptr) {
            ChainNode<T> *temp = first;
            first = first->link;
            delete temp;
        }
    }

    iterator Begin() const { return iterator(first); }
    iterator End() const { return iterator(nullptr); }
};

// 3. 泛型 ChainIterator 類別
template <class T>
class ChainIterator {
private:
    ChainNode<T> *current;
public:
    ChainIterator(ChainNode<T> *startNode = nullptr) : current(startNode) {}

    T &operator*() const { return current->data; }
    T *operator->() const { return &current->data; }

    ChainIterator &operator++() {
        if (current) current = current->link;
        return *this;
    }

    ChainIterator operator++(int) {
        ChainIterator old = *this;
        if (current) current = current->link;
        return old;
    }

    bool operator!=(const ChainIterator &other) const {
        return current != other.current;
    }

    bool operator==(const ChainIterator &other) const {
        return current == other.current;
    }
};

// 多項式節點結構（coef, exp, link）
struct PolyNode {
    int coef;
    int exp;
    PolyNode *link;

    PolyNode(int c = 0, int e = -1, PolyNode *l = nullptr)
        : coef(c), exp(e), link(l) {}
};

// 4. Polynomial 類別（具 Header Node 之環狀鏈結串列 + 5. Available Lists）
class Polynomial {
private:
    PolyNode *header;        // 環狀鏈結串列的標頭節點 (header->exp = -1)
    static PolyNode *avail;  // Available Space List（可用空間串列）

    // 從 Available Space List 取得節點
    static PolyNode *GetNode(int coef = 0, int exp = -1, PolyNode *link = nullptr) {
        PolyNode *node;
        if (avail != nullptr) {
            node = avail;
            avail = avail->link;
        } else {
            node = new PolyNode;
        }
        node->coef = coef;
        node->exp = exp;
        node->link = link;
        return node;
    }

    // 將單一節點歸還至 Available Space List
    static void RetNode(PolyNode *node) {
        if (node == nullptr) return;
        node->link = avail;
        avail = node;
    }

    // 清空有效項節點並歸還至 avail（保留 header）
    void ClearTerms() {
        if (header == nullptr) return;
        PolyNode *curr = header->link;
        while (curr != header) {
            PolyNode *nextNode = curr->link;
            RetNode(curr);
            curr = nextNode;
        }
        header->link = header;
    }

    // 在串列尾端插入新節點（維持降冪且係數非零）
    void Attach(int coef, int exp) {
        if (coef == 0) return;
        PolyNode *last = header;
        while (last->link != header) {
            last = last->link;
        }
        PolyNode *newNode = GetNode(coef, exp, header);
        last->link = newNode;
    }

    // 將單一項（coef * x^exp）依降冪合併進目前多項式（供乘法使用）
    void InsertTermSorted(int coef, int exp) {
        if (coef == 0) return;

        PolyNode *prev = header;
        PolyNode *curr = header->link;

        while (curr != header && curr->exp > exp) {
            prev = curr;
            curr = curr->link;
        }

        if (curr != header && curr->exp == exp) {
            curr->coef += coef;
            if (curr->coef == 0) {
                prev->link = curr->link;
                RetNode(curr);
            }
        } else {
            PolyNode *newNode = GetNode(coef, exp, curr);
            prev->link = newNode;
        }
    }

public:
    // 預設建構子：建立僅含 header 的空環狀串列
    Polynomial() {
        header = GetNode(0, -1, nullptr);
        header->link = header;
    }

    // (c) Copy Constructor
    Polynomial(const Polynomial &a) {
        header = GetNode(0, -1, nullptr);
        header->link = header;
        for (PolyNode *curr = a.header->link; curr != a.header; curr = curr->link) {
            Attach(curr->coef, curr->exp);
        }
    }

    // (d) Assignment Operator
    Polynomial &operator=(const Polynomial &a) {
        if (this == &a) return *this;
        ClearTerms();
        for (PolyNode *curr = a.header->link; curr != a.header; curr = curr->link) {
            Attach(curr->coef, curr->exp);
        }
        return *this;
    }

    // (e) Destructor：將所有節點（含 header）歸還至 Available Space List
    ~Polynomial() {
        if (header != nullptr) {
            ClearTerms();
            RetNode(header);
            header = nullptr;
        }
    }

    // 釋放目前所有可用空間節點（程式結束前可呼叫，避免靜態串列殘留）
    static void ClearAvail() {
        while (avail != nullptr) {
            PolyNode *temp = avail;
            avail = avail->link;
            delete temp;
        }
    }

    // (f) Addition (*this + b)
    Polynomial operator+(const Polynomial &b) const {
        Polynomial result;
        PolyNode *aCurr = header->link;
        PolyNode *bCurr = b.header->link;

        while (aCurr != header && bCurr != b.header) {
            if (aCurr->exp == bCurr->exp) {
                int sum = aCurr->coef + bCurr->coef;
                if (sum != 0) {
                    result.Attach(sum, aCurr->exp);
                }
                aCurr = aCurr->link;
                bCurr = bCurr->link;
            } else if (aCurr->exp > bCurr->exp) {
                result.Attach(aCurr->coef, aCurr->exp);
                aCurr = aCurr->link;
            } else {
                result.Attach(bCurr->coef, bCurr->exp);
                bCurr = bCurr->link;
            }
        }

        while (aCurr != header) {
            result.Attach(aCurr->coef, aCurr->exp);
            aCurr = aCurr->link;
        }

        while (bCurr != b.header) {
            result.Attach(bCurr->coef, bCurr->exp);
            bCurr = bCurr->link;
        }

        return result;
    }

    // (g) Subtraction (*this - b)
    Polynomial operator-(const Polynomial &b) const {
        Polynomial result;
        PolyNode *aCurr = header->link;
        PolyNode *bCurr = b.header->link;

        while (aCurr != header && bCurr != b.header) {
            if (aCurr->exp == bCurr->exp) {
                int diff = aCurr->coef - bCurr->coef;
                if (diff != 0) {
                    result.Attach(diff, aCurr->exp);
                }
                aCurr = aCurr->link;
                bCurr = bCurr->link;
            } else if (aCurr->exp > bCurr->exp) {
                result.Attach(aCurr->coef, aCurr->exp);
                aCurr = aCurr->link;
            } else {
                result.Attach(-bCurr->coef, bCurr->exp);
                bCurr = bCurr->link;
            }
        }

        while (aCurr != header) {
            result.Attach(aCurr->coef, aCurr->exp);
            aCurr = aCurr->link;
        }

        while (bCurr != b.header) {
            result.Attach(-bCurr->coef, bCurr->exp);
            bCurr = bCurr->link;
        }

        return result;
    }

    // (h) Multiplication (*this * b)
    Polynomial operator*(const Polynomial &b) const {
        Polynomial result;
        for (PolyNode *aCurr = header->link; aCurr != header; aCurr = aCurr->link) {
            for (PolyNode *bCurr = b.header->link; bCurr != b.header; bCurr = bCurr->link) {
                int newCoef = aCurr->coef * bCurr->coef;
                int newExp = aCurr->exp + bCurr->exp;
                result.InsertTermSorted(newCoef, newExp);
            }
        }
        return result;
    }

    // (i) Evaluate at x
    float Evaluate(float x) const {
        float sum = 0.0f;
        for (PolyNode *curr = header->link; curr != header; curr = curr->link) {
            sum += static_cast<float>(curr->coef) * pow(x, curr->exp);
        }
        return sum;
    }

    // (a) Input operator: n, c1, e1, c2, e2, ..., cn, en
    friend istream &operator>>(istream &is, Polynomial &x) {
        x.ClearTerms();
        int n = 0;
        if (!(is >> n)) return is;

        for (int i = 0; i < n; i++) {
            int c = 0, e = 0;
            is >> c >> e;
            if (c != 0) {
                x.InsertTermSorted(c, e);
            }
        }
        return is;
    }

    // (b) Output operator: n, c1, e1, c2, e2, ..., cn, en
    friend ostream &operator<<(ostream &os, Polynomial &x) {
        int count = 0;
        for (PolyNode *curr = x.header->link; curr != x.header; curr = curr->link) {
            if (curr->coef != 0) count++;
        }

        os << count;
        for (PolyNode *curr = x.header->link; curr != x.header; curr = curr->link) {
            if (curr->coef != 0) {
                os << " " << curr->coef << " " << curr->exp;
            }
        }
        return os;
    }
};

// 初始化靜態 Available Space List
PolyNode *Polynomial::avail = nullptr;

int main() {
    Polynomial p1, p2;
    cout << "請依格式輸入 p1 (n c1 e1 c2 e2 ...): ";
    cin >> p1;

    cout << "請依格式輸入 p2 (n c1 e1 c2 e2 ...): ";
    cin >> p2;

    Polynomial pCopy(p1);
    Polynomial pAssign;
    pAssign = p2;

    Polynomial sum = p1 + p2;
    Polynomial diff = p1 - p2;
    Polynomial prod = p1 * p2;

    cout << "\n=== 輸出結果（外部表示法：n c1 e1 ...） ===" << endl;
    cout << "p1:      " << p1 << endl;
    cout << "p2:      " << p2 << endl;
    cout << "pCopy:   " << pCopy << endl;
    cout << "pAssign: " << pAssign << endl;
    cout << "p1 + p2: " << sum << endl;
    cout << "p1 - p2: " << diff << endl;
    cout << "p1 * p2: " << prod << endl;

    float xVal = 2.0f;
    cout << "p1(" << xVal << ") = " << p1.Evaluate(xVal) << endl;

    Polynomial::ClearAvail();
```

    return 0;
}
