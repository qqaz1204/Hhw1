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
