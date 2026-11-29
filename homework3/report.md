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

-一元多項式可表示為數學式：
$$p(x) = c_1x^{e_1} + c_2x^{e_2} + \dots + c_nx^{e_n}$$
其中係數 $c_i$ 為整數、指數 $e_i$ 依嚴格降冪排列（$e_1 > e_2 > \dots > e_n$），外部輸入與輸出皆採用整數序列 `n, c1, e1, c2, e2, ..., cn, en`（`n` 為非零項數）[cite: 3]。

### 1. 環狀鏈結串列與 Header Node 策略
* **哨兵節點設計**：建立一個 `header` 節點（可將 `exp` 設為 `-1`），其 `link` 指向最高次項，最後一項的 `link` 指回 `header` 形成環狀；空多項式（$p(x) = 0$）則讓 `header->link = header`[cite: 3, 4]。
* **簡化邊界判斷**：有了 `header` 節點後，無論串列是否為空，走訪起點與終點都統一以 `curr != header` 判斷，不需要額外處理首節點插入或刪除的特殊情況[cite: 3, 4]。

### 2. Available Space List 記憶體回收策略
* **節點重用機制**：維護靜態指標 `avail` 作為可用節點串列；取得節點（`GetNode`）時優先從 `avail` 取出，若 `avail` 為空才用 `new` 配置新節點[cite: 3, 4]。
* **回收不立即釋放**：解構子（`~Polynomial()`）或清除舊項時，透過 `RetNode` 將節點插回 `avail` 前端，避免在加減乘與暫時物件頻繁建立、銷毀時反覆向系統申請與釋放記憶體[cite: 3, 4]。

### 3. 加法（`operator+`）與減法（`operator-`）策略
* **雙指標同步掃描**：同時從 `*this` 與 `b` 的第一個有效項開始往後走訪（利用兩者皆為指數降冪排列的特性）[cite: 3]：
  * **指數相同**：係數相加（`+`）或相減（`-`）；若結果不為 `0`，才建立新節點接在結果串列尾端，並讓兩個指標同時前進。
  * **指數不同**：將指數較大的那一項直接複製到結果串列，只讓該方指標前進。
  * **剩餘項次補齊**：當其中一方走訪完畢後，把另一方剩餘的項次依序接上即可。

### 4. 乘法（`operator*`）與求值（`Evaluate`）策略
* **逐項相乘並合併同類項**：走訪 `*this` 的每一項，再搭配 `b` 的每一項相乘，得到新係數 `a.coef * b.coef` 與新指數 `a.exp + b.exp`；接著依降冪插入結果串列，若遇到相同指數則將係數累加（若累加後為 `0` 則移除該節點並回收）[cite: 3]。
* **代入求值**：走訪環狀串列中的每個非零項，計算 `coef * pow(x, exp)` 並累加總和，最後回傳浮點數結果[cite: 3]。

### 5. 運算子多載與複製控制策略
* **輸入輸出（`>>` 與 `<<`）**：`operator>>` 先清空舊有項次，讀入 `n` 與 `n` 組 `(coef, exp)`，忽略係數為 `0` 的項並維持降冪順序；`operator<<` 統計非零項數量後，依序輸出 `count c1 e1 c2 e2 ...`[cite: 3]。
* **深層複製與賦值**：實作複製建構子與 `operator=`，逐一複製節點內容而非共用指標，避免多個物件共用同一串列造成重複回收或指標錯亂[cite: 3]。

---

## 程式實作

```cpp
#include <iostream>
#include <cmath>
#include <algorithm>

using namespace std;

template <class T>
class ChainNode {
public:
    T data;
    ChainNode<T> *link;

    ChainNode(const T &element = T(), ChainNode<T> *next = nullptr)
        : data(element), link(next) {}
};

template <class T>
class ChainIterator;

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

struct PolyNode {
    int coef;
    int exp;
    PolyNode *link;

    PolyNode(int c = 0, int e = -1, PolyNode *l = nullptr)
        : coef(c), exp(e), link(l) {}
};

class Polynomial {
private:
    PolyNode *header;       
    static PolyNode *avail;  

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

    static void RetNode(PolyNode *node) {
        if (node == nullptr) return;
        node->link = avail;
        avail = node;
    }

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

    void Attach(int coef, int exp) {
        if (coef == 0) return;
        PolyNode *last = header;
        while (last->link != header) {
            last = last->link;
        }
        PolyNode *newNode = GetNode(coef, exp, header);
        last->link = newNode;
    }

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

    Polynomial() {
        header = GetNode(0, -1, nullptr);
        header->link = header;
    }

    Polynomial(const Polynomial &a) {
        header = GetNode(0, -1, nullptr);
        header->link = header;
        for (PolyNode *curr = a.header->link; curr != a.header; curr = curr->link) {
            Attach(curr->coef, curr->exp);
        }
    }

    Polynomial &operator=(const Polynomial &a) {
        if (this == &a) return *this;
        ClearTerms();
        for (PolyNode *curr = a.header->link; curr != a.header; curr = curr->link) {
            Attach(curr->coef, curr->exp);
        }
        return *this;
    }

    ~Polynomial() {
        if (header != nullptr) {
            ClearTerms();
            RetNode(header);
            header = nullptr;
        }
    }

    static void ClearAvail() {
        while (avail != nullptr) {
            PolyNode *temp = avail;
            avail = avail->link;
            delete temp;
        }
    }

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

    float Evaluate(float x) const {
        float sum = 0.0f;
        for (PolyNode *curr = header->link; curr != header; curr = curr->link) {
            sum += static_cast<float>(curr->coef) * pow(x, curr->exp);
        }
        return sum;
    }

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

    cout << "\n=== 輸出結果 ===" << endl;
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
    return 0;
}

```

## 效能分析

設多項式 $A$ 之非零項數為 $m$，多項式 $B$ 之非零項數為 $n$：

| 演算法 / 成員函式 | 時間複雜度 (Time) | 空間複雜度 (Space) | 主要效能瓶頸與運算細節 |
| :--- | :---: | :---: | :--- |
| **`operator+` / `operator-`** | $\mathcal{O}(m + n)$ | $\mathcal{O}(m + n)$ | **雙指標同步走訪**：利用降冪有序性線性合併或相減，同指數係數為 `0` 時不建立節點。 |
| **`operator*`** | $\mathcal{O}(m \cdot n \cdot (m + n))$ | $\mathcal{O}(m \cdot n)$ | **雙重走訪與有序插入合併**：共產生最多 $m \cdot n$ 個乘積項，每次插入合併最多走訪結果串列長度。 |
| **`Evaluate`** | $\mathcal{O}(m)$ | $\mathcal{O}(1)$ | **單次環狀走訪**：走訪 $m$ 個節點，累加 `coef * pow(x, exp)` 運算結果。 |
| **建構 / 解構 (`GetNode` / `RetNode`)** | $\mathcal{O}(k)$ | $\mathcal{O}(k)$ | **Available Space List 重用**：建立與回收 $k$ 個節點皆為 $\mathcal{O}(1)$ 指標操作，降低動態配置開銷。 |

## 測試與驗證

針對環狀鏈結串列表示法之加減乘、求值、同類項消去與零多項式等邊界條件，設計以下測試案例矩陣（輸入/輸出皆採 `n c1 e1 c2 e2 ...` 格式）：

| 測試編號 (Case ID) | 輸入 $p_1$ | 輸入 $p_2$ | 測試操作 (Operation) | 預期輸出結果 (Expected Result) |
| :---: | :--- | :--- | :--- | :--- |
| **1** | `3 3 2 2 1 1 0` ($3x^2 + 2x + 1$) | `2 1 1 5 0` ($x + 5$) | `p1 + p2` | `3 3 2 3 1 6 0` ($3x^2 + 3x + 6$) |
| **2** | `3 3 2 2 1 1 0` ($3x^2 + 2x + 1$) | `2 1 1 5 0` ($x + 5$) | `p1 - p2` | `3 3 2 1 1 -4 0` ($3x^2 + x - 4$) |
| **3** | `3 3 2 2 1 1 0` ($3x^2 + 2x + 1$) | `2 1 1 5 0` ($x + 5$) | `p1 * p2` | `4 3 3 17 2 11 1 5 0` ($3x^3 + 17x^2 + 11x + 5$) |
| **4** | `2 1 2 -4 0` ($x^2 - 4$) | `2 -1 2 4 0` ($-x^2 + 4$) | `p1 + p2` | `0` (所有項抵銷為零多項式) |
| **5** | `2 2 3 -5 0` ($2x^3 - 5$) | `2 2 3 -5 0` ($2x^3 - 5$) | `p1 - p2` | `0` (相同多項式相減為零) |
| **6** | `2 2 2 3 0` ($2x^2 + 3$) | 代入 $x = 2.0$ (`Evaluate(2.0f)`) | `p1.Evaluate(2.0f)` | `11` ($2 \times 2^2 + 3 = 11$) |

## 結論

| 檢討項目 | 開發重點與心得總結 |
| :--- | :--- |
| **1. 環狀串列與 Header Node** | 使用具 Header Node 的環狀鏈結串列後，空多項式與非空多項式具有統一的起終點判斷條件（`curr != header`），大幅簡化了走訪與插入邏輯，同時支援任意高次稀疏多項式而無需預估陣列容量。 |
| **2. Available Space List 機制** | 在多項式加減乘與區域變數頻繁建立、銷毀的過程中，透過靜態 `avail` 串列回收與重用節點，能有效減少動態記憶體配置次數，並確保複製建構子與指定運算子運作安全。 |
| **3. 綜合評述** | 本次實作完整涵蓋多項式環狀鏈結串列表示法、I/O 運算子多載、加減乘運算、代入求值與節點回收機制，在一般運算與邊界案例下皆能正確輸出。 |

## 申論及開發報告

### 1. 為什麼環狀鏈結串列搭配 Header Node 與 Available Space List 適合多項式？

- **消除空串列與首節點邊界例外**
  在一般單向鏈結串列中，插入或刪除第一個節點時往往需要特別修改 `first` 指標，且空串列判斷與非空串列不同。引入 `header` 節點並形成環狀結構後，即使多項式為 `0`（僅剩 `header` 指向自己），走訪與插入操作也能以一致的指標邏輯處理，減少邊界錯誤。

- **降低頻繁配置與釋放節點的開銷**
  多項式在進行 `operator+`、`operator-` 或 `operator*` 時，會頻繁產生暫時物件與節點。若每次都直接呼叫 `new` 與 `delete`，在大量運算下容易產生記憶體碎片與配置開銷；搭配 Available Space List（`GetNode` / `RetNode`），可將剛釋放的節點立即重用，提升整體執行效率。

---

### 2. 陣列表示法（Homework 2）與環狀鏈結串列表示法（Homework 3）之比較

- **動態擴充與插入成本**
  陣列表示法在項數增加或進行合併時，可能需要重新配置較大陣列並搬移元素；環狀鏈結串列則以節點指標串接，新增或移除單一項次不需要搬移整塊連續記憶體，對動態變動的多項式更具彈性。

- **記憶體局部性與實作複雜度**
  陣列具有較佳的快取局部性（Cache Locality），但需謹慎處理深複製與容量擴充；鏈結串列每個節點額外帶有 `link` 指標空間，且乘法若逐項插入合併仍需走訪串列尋找位置，因此在設計時需平衡指標操作與合併順序。

---

### 3. 運算子多載與外部表示法之體會

- **統一外部序列格式（`n c1 e1 ...`）**
  透過多載 `>>` 與 `<<`，可直接依題目規定的序列格式讀寫多項式，並在 `operator>>` 中過濾係數為 `0` 的項次與維持降冪順序，確保內部串列狀態始終符合規範。

- **算術運算子與求值介面整合**
  將 `+`、`-`、`*` 多載為 `const` 成員函式後，可在不修改原運算元 `*this` 與 `b` 的前提下回傳新多項式物件，搭配複製建構子與指定運算子，使多項式運算在語意與安全上更接近內建數值型別。
```[cite: 3, 4]
