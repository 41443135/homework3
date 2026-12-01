#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
using namespace std;
template <class T>//宣告樣板類別 Chain 讓它可以裝不同型別 T
class Chain;
template <class T>
class ChainIterator;
template <class T>//定義單向鏈結串列節點類別ChainNode
class ChainNode{//節點代表串列中的一個元素
    friend class Chain<T>;
    friend class ChainIterator<T>;
public:
    ChainNode(const T& val = T(), ChainNode<T>* ptr = nullptr)//建立節點預設值為T()與nullptr
        : item(val), next(ptr) {}
private:
    T item;
    ChainNode<T>* next;
};
template <class T>
class ChainIterator{//用來走訪Chain中的節點
public:
    ChainIterator(ChainNode<T>* start = nullptr) : pos(start) {}
    T& operator*() const { return pos->item; }
    T* operator->() const { return &(pos->item); }
    ChainIterator& operator++(){
        pos = pos->next;
        return *this;
    }
    ChainIterator operator++(int){
        ChainIterator temp = *this;
        pos = pos->next;
        return temp;
    }
    bool operator==(const ChainIterator& rhs) const { return pos == rhs.pos; }//判斷兩個迭代器是否指到同一節點
    bool operator!=(const ChainIterator& rhs) const { return pos != rhs.pos; }//判斷兩個迭代器是否指到不同節點
private:
    ChainNode<T>* pos;//目前走訪到的節點指標
};
template <class T>
class Chain{//管理head與tail的鏈結串列
public:
    using iterator = ChainIterator<T>;
    Chain() : head(nullptr), tail(nullptr) {}
    ~Chain(){
        while (head != nullptr){
            ChainNode<T>* victim = head;//暫存目前要刪除的節點
            head = head->next;
            delete victim;
        }
        tail = nullptr;//尾端指標歸零
    }
    Chain(const Chain&) = delete;//停用複製建構子避免淺拷貝造成雙重 delete
    Chain& operator=(const Chain&) = delete;
    void PushBack(const T& val){//在串列尾端新增一個元素
        ChainNode<T>* node = new ChainNode<T>(val, nullptr);//配置新節點
        if (head == nullptr){
            head = tail = node;
        }
        else{
            tail->next = node;
            tail = node;
        }
    }
    iterator Begin() const { return iterator(head); }
    iterator End() const { return iterator(nullptr); }//單向非環狀 Chain 以 nullptr當終點
private:
    ChainNode<T>* head;
    ChainNode<T>* tail;
};
struct TermNode{//多項式節點結構代表一個項次（係數 + 指數 + 下一項指標）
    int coef;
    int exp;
    TermNode* link;
    TermNode(int c = 0, int e = -1, TermNode* nxt = nullptr)
        : coef(c), exp(e), link(nxt) {}
};
class Polynomial{
    friend istream& operator>>(istream& is, Polynomial& x);
    friend ostream& operator<<(ostream& os, const Polynomial& x);
public:
    Polynomial();
    Polynomial(const Polynomial& a);
    const Polynomial& operator=(const Polynomial& a);
    ~Polynomial();
    Polynomial operator+(const Polynomial& b) const;
    Polynomial operator-(const Polynomial& b) const;
    Polynomial operator*(const Polynomial& b) const;
    float Evaluate(float x) const;
    static int AvailSize();
    static void ReleaseAvail();
private:
    TermNode* header;
    static TermNode* avail;//全類別共用的回收節點串列
    static TermNode* BorrowNode(int c = 0, int e = -1, TermNode* nxt = nullptr);
    static void ReturnNode(TermNode* node);
    void ResetToEmpty();
    void RecycleRing();
    void InsertOrdered(int c, int e);
    Polynomial LinearCombine(const Polynomial& b, int sign) const;
};
TermNode* Polynomial::avail = nullptr;
TermNode* Polynomial::BorrowNode(int c, int e, TermNode* nxt){
    TermNode* node = nullptr;
    if (avail != nullptr){
        node = avail;
        avail = avail->link;
        node->coef = c;
        node->exp = e;
        node->link = nxt;
    }
    else{
        node = new TermNode(c, e, nxt);
    }
    return node;
}
void Polynomial::ReturnNode(TermNode* node){
    if (node == nullptr) return;
    node->coef = 0;
    node->exp = -1;
    node->link = avail;
    avail = node;
}
int Polynomial::AvailSize(){
    int count = 0;
    for (TermNode* cur = avail; cur != nullptr; cur = cur->link){
        ++count;
    }
    return count;
}
void Polynomial::ReleaseAvail(){//程式結束前真正把avail裡所有節點delete掉
    while (avail != nullptr){
        TermNode* nxt = avail->link;
        delete avail;
        avail = nxt;
    }
}
Polynomial::Polynomial(){
    header = BorrowNode(0, -1, nullptr);
    header->link = header;
}
void Polynomial::ResetToEmpty(){
    if (header == nullptr){
        header = BorrowNode(0, -1, nullptr);
        header->link = header;
        return;
    }
    TermNode* cur = header->link;
    while (cur != header){
        TermNode* nxt = cur->link;
        ReturnNode(cur);
        cur = nxt;
    }
    header->link = header;
}
void Polynomial::RecycleRing(){//解構時連同header一起還給avail
    if (header == nullptr) 
        return;
    TermNode* cur = header->link;
    while (cur != header){
        TermNode* nxt = cur->link;
        ReturnNode(cur);
        cur = nxt;
    }
    ReturnNode(header);
    header = nullptr;
}
Polynomial::Polynomial(const Polynomial& a){//為*this配置獨立節點避免與a共用同一批節點
    header = BorrowNode(0, -1, nullptr);
    header->link = header;
    TermNode* rear = header;
    for (TermNode* p = a.header->link; p != a.header; p = p->link){
        TermNode* copyNode = BorrowNode(p->coef, p->exp, header);
        rear->link = copyNode;
        rear = copyNode;
    }
}
const Polynomial& Polynomial::operator=(const Polynomial& a){
    if (this == &a)
        return *this;
    ResetToEmpty();
    TermNode* rear = header;
    for (TermNode* p = a.header->link; p != a.header; p = p->link){
        TermNode* copyNode = BorrowNode(p->coef, p->exp, header);
        rear->link = copyNode;
        rear = copyNode;
    }
    return *this;
}
Polynomial::~Polynomial(){
    RecycleRing();
}
void Polynomial::InsertOrdered(int c, int e){
    if (c == 0) 
        return;
    TermNode* prev = header;
    TermNode* cur = header->link;
    while (cur != header && cur->exp > e){
        prev = cur;
        cur = cur->link;
    }
    if (cur != header && cur->exp == e){
        cur->coef += c;
        if (cur->coef == 0){
            prev->link = cur->link;
            ReturnNode(cur);
        }
    }
    else{
        TermNode* newNode = BorrowNode(c, e, cur);
        prev->link = newNode;
    }
}
istream& operator>>(istream& is, Polynomial& x){
    int n = 0;
    if (!(is >> n))
        return is;
    x.ResetToEmpty();
    for (int i = 0; i < n; ++i){
        int c = 0, e = 0;
        if (!(is >> c >> e)) 
            break;
        x.InsertOrdered(c, e);
    }
    return is;
}
ostream& operator<<(ostream& os, const Polynomial& x){
    if (x.header == nullptr || x.header->link == x.header){
        os << "0";
        return os;
    }
    bool first = true;
    for (TermNode* cur = x.header->link; cur != x.header; cur = cur->link){
        int c = cur->coef;
        int e = cur->exp;
        int absC = (c < 0) ? -c : c;
        if (first){
            if (c < 0) os << "-";
            first = false;
        }
        else{
            os << (c < 0 ? " - " : " + ");
        }
        if (e == 0){
            os << absC;
        }
        else{
            if (absC != 1) os << absC;
            os << "x";
            if (e != 1) os << "^" << e;
        }
    }
    return os;
}
Polynomial Polynomial::LinearCombine(const Polynomial& b, int sign) const{
    Polynomial ans;
    TermNode* rear = ans.header;
    TermNode* p = header->link;
    TermNode* q = b.header->link;
    while (p != header && q != b.header){
        if (p->exp > q->exp){
            rear->link = BorrowNode(p->coef, p->exp, ans.header);
            rear = rear->link;
            p = p->link;
        }
        else if (q->exp > p->exp){
            rear->link = BorrowNode(sign * q->coef, q->exp, ans.header);
            rear = rear->link;
            q = q->link;
        }
        else{
            int combined = p->coef + sign * q->coef;
            if (combined != 0){
                rear->link = BorrowNode(combined, p->exp, ans.header);
                rear = rear->link;
            }
            p = p->link;
            q = q->link;
        }
    }
    while (p != header){
        rear->link = BorrowNode(p->coef, p->exp, ans.header);
        rear = rear->link;
        p = p->link;
    }
    while (q != b.header){
        rear->link = BorrowNode(sign * q->coef, q->exp, ans.header);
        rear = rear->link;
        q = q->link;
    }
    return ans;
}
Polynomial Polynomial::operator+(const Polynomial& b) const{
    return LinearCombine(b, 1);
}
Polynomial Polynomial::operator-(const Polynomial& b) const{
    return LinearCombine(b, -1);
}
Polynomial Polynomial::operator*(const Polynomial& b) const{
    Polynomial prod;
    for (TermNode* p = header->link; p != header; p = p->link){
        for (TermNode* q = b.header->link; q != b.header; q = q->link){
            prod.InsertOrdered(p->coef * q->coef, p->exp + q->exp);
        }
    }
    return prod;
}
float Polynomial::Evaluate(float x) const{
    double sum = 0.0;
    double base = static_cast<double>(x);
    for (TermNode* cur = header->link; cur != header; cur = cur->link){
        sum += static_cast<double>(cur->coef) * pow(base, cur->exp);
    }
    return static_cast<float>(sum);
}
static void RunChainCheck(){
    Chain<int> list;
    list.PushBack(10);
    list.PushBack(20);
    list.PushBack(30);
    cout << "Chain 元素: ";
    for (Chain<int>::iterator it = list.Begin(); it != list.End(); ++it){
        cout << *it << ' ';
    }
    cout << '\n';
}
static void PrintMenu(){
    cout << "\n===== 選單 =====\n"
        << "1. 輸入 A\n"
        << "2. 輸入 B\n"
        << "3. 顯示 A 和 B\n"
        << "4. A + B\n"
        << "5. A - B\n"
        << "6. A * B\n"
        << "7. 代入 x 求 A 的值\n"
        << "8. 代入 x 求 B 的值\n"
        << "9. 測試複製建構子與賦值\n"
        << "10. 測試 Chain 與 ChainIterator\n"
        << "11. 顯示 available-space list 的節點數\n"
        << "0. 離開\n"
        << "請選擇: ";
}
int main() {
    {//這層大括號讓A、B在ReleaseAvail()前先解構 把節點還回avail
        Polynomial A, B;
        int opt = -1;
        float valX = 0.0f;
        do {
            PrintMenu();
            if (!(cin >> opt)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "輸入無效，請輸入數字\n";
                continue;
            }
            switch (opt) {
            case 1:
                cout << "輸入格式: n c1 e1 c2 e2 ... cn en\n";
                cin >> A;
                break;
            case 2:
                cout << "輸入格式: n c1 e1 c2 e2 ... cn en\n";
                cin >> B;
                break;
            case 3:
                cout << "A = " << A << '\n';
                cout << "B = " << B << '\n';
                break;
            case 4:
                cout << "A + B = " << (A + B) << '\n';
                break;
            case 5:
                cout << "A - B = " << (A - B) << '\n';
                break;
            case 6:
                cout << "A * B = " << (A * B) << '\n';
                break;
            case 7:
                cout << "x = ";
                cin >> valX;
                cout << "A(" << valX << ") = " << A.Evaluate(valX) << '\n';
                break;
            case 8:
                cout << "x = ";
                cin >> valX;
                cout << "B(" << valX << ") = " << B.Evaluate(valX) << '\n';
                break;
            case 9: {
                Polynomial tempCopy(A);
                cout << "tempCopy(A) = " << tempCopy << '\n';
                tempCopy = B;
                cout << "tempCopy = B -> " << tempCopy << '\n';
                tempCopy = tempCopy;
                cout << "tempCopy = tempCopy -> " << tempCopy << '\n';
                break;
            }
            case 10:
                RunChainCheck();
                break;
            case 11:
                cout << "available-space list 目前有 " << Polynomial::AvailSize() << " 個節點\n";
                break;
            case 0:
                cout << "離開程式\n";
                break;
            default:
                cout << "無效選項，請重新選擇\n";
                break;
            }
        } while (opt != 0);
    }
    Polynomial::ReleaseAvail();
    return 0;
}
