#include <iostream>
#include <stdexcept>

using namespace std;

struct MatrixNode {
    int row;
    int col;
    int value;
    MatrixNode *rowLink;
    MatrixNode *colLink; 

    MatrixNode(int r = 0, int c = 0, int v = 0, MatrixNode *rl = nullptr, MatrixNode *cl = nullptr)
        : row(r), col(c), value(v), rowLink(rl), colLink(cl) {}
};

class Matrix {
private:
    MatrixNode *headNode;    
    int rows;                
    int cols;                
    static MatrixNode *avail;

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

    static void RetNode(MatrixNode *node) {
        if (node == nullptr) return;
        node->rowLink = avail;
        node->colLink = nullptr;
        avail = node;
    }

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

    static int CompareRowMajor(int r1, int c1, int r2, int c2) {
        if (r1 != r2) return (r1 < r2) ? -1 : 1;
        if (c1 != c2) return (c1 < c2) ? -1 : 1;
        return 0;
    }
    static int CompareColMajor(int r1, int c1, int r2, int c2) {
        if (c1 != c2) return (c1 < c2) ? -1 : 1;
        if (r1 != r2) return (r1 < r2) ? -1 : 1;
        return 0;
    }

    void InsertOrAddTerm(int r, int c, int v) {
        if (v == 0) return;

        MatrixNode *rPrev = headNode;
        MatrixNode *rCurr = headNode->rowLink;
        while (rCurr != headNode && CompareRowMajor(rCurr->row, rCurr->col, r, c) < 0) {
            rPrev = rCurr;
            rCurr = rCurr->rowLink;
        }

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

        MatrixNode *newNode = GetNode(r, c, v);
        newNode->rowLink = rCurr;
        rPrev->rowLink = newNode;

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

    ~Matrix() {
        if (headNode != nullptr) {
            ClearTerms();
            RetNode(headNode);
            headNode = nullptr;
        }
    }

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
            throw invalid_argument("不符");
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
            throw invalid_argument("不符");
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
            throw invalid_argument("不符");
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

    Matrix Transpose() const {
        Matrix result;
        result.rows = cols;
        result.cols = rows;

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
    cout << "請輸入矩陣 A（格式：rows cols n value）：\n";
    cin >> A;
    cout << "請輸入矩陣 B（格式：rows cols n value）：\n";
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
