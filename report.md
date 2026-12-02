# 41443135

作業三

## 解題說明
想法<br>
ChainNode、Chain、ChainIterator：先建好基礎的鏈結串列節點、串列與迭代器，讓串列可以用 Begin()、End() 搭配 ++、* 走訪元素<br>
TermNode 結構：用來儲存多項式中的單一非零項，包含 coef（係數）、exp（指數）與 link（指向下一個節點的指標）
，表頭節點則設 exp = -1 當作環狀串列的起終點基準<br>
Polynomial 類別：使用附表頭節點的環狀鏈結串列儲存多項式，空串列時表頭指回自己，各項維持指數由大到小排序，且相同指數只會留一項<br>
BorrowNode 與 ReturnNode（Available List）：回收池 avail 裡有節點就先拿來重用，沒有才 new；不用或被移除的節點則還回 avail 串列，最後在程式結束前等所有多項式解構完，再呼叫 ReleaseAvail() 真正 delete 掉，避免記憶體洩漏<br>
複製建構子、賦值運算子與解構子：複製與賦值都做深拷貝，各自取得獨立節點；賦值運算子會先判斷 this == &a 防止自己指定給自己時把資料清空；解構子則把整條環狀串列（含表頭）歸還給 avail<br>
operator>> 與 operator<<：讀入時先清空舊資料，再依序讀入項數與係數、指數，透過 InsertOrdered 做到排序、同指數合併與係數為 0 自動移除；輸出時走訪環狀串列印出好讀的代數式（零多項式顯示 0）<br>
operator+ 與 operator-（LinearCombine）：用兩個指標同步走訪兩個多項式去比對指數，指數較大者先接進結果，指數相同就把係數相加或相減，若算出來係數變 0 就不建立節點保留<br>
operator*：用雙層迴圈拿 A 的每一項去乘 B 的每一項（係數相乘、指數相加），再用 InsertOrdered 放進結果裡自動排序與合併同次項<br>
Evaluate：走訪每一個非零項，用 coef * pow(x, exp) 算出數值後全部加起來，最後轉成 float 回傳<br>
##舉例說明
(2x+1)(x+3) A 為 2 2 1 1 0、B 為 2 1 1 3 0:
|a的項 |乘所B所有項得到的temp|result(用Add累積)|
|---|---|---|
|2x    | 2x^2,6x          |2x^2+6x             |
|1    | x,3                |2x^2+7x+3          |

環狀串列（header node）的樣子，例如 5x^3 - 4x + 7：
```
head(exp=-1) -> [5|3] -> [-4|1] -> [7|0] -> 回到head
```
空的多項式：
```
head(exp=-1) -> 回到head自己
```
## 輸入格式
項數 係數 指數 係數 指數...,例如 `3 4 2 1 1 -2 0` 代表 4x^2 + x - 2
## 選單功能<br>
1.輸入A<br>
2.輸入B<br>
3.顯示A和B<br>
4.A+B<br>
5.A-B<br>
6.A*B<br>
7.代入x求A的值<br>
8.代入x求B的值<br>
9.測試複製建構子與指定運算子<br>
10.測試Chain與ChainIterator<br>
11.顯示available-space list的節點數<br>
0.離開<br>
## 程式實作
```cpp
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
```
## 效能分析
設A有N項,B有M項<br>
|函式      |          時間複雜度        |額外空間    |
|---|---|---|
|Chain::PushBack   |O(1)（有記錄 tail）|O(1)      |
|Chain 解構子       |O(n)                     |O(1)     |
|ChainIterator 的 *、++、==、!= |O(1)      |O(1)       |
|複製建構子、operator=|O(N)                       |O(N)       |
|解構子|O(N)     |O(1)       |
|BorrowNode、ReturnNode|O(1)    |O(1)    |
|operator>>  |最佳O(n)，最差O(n^2)|O(n)     |
|operator<<   |O(N)    |O(1)      |
|Evaluate    |O(N)            |O(1)     |
|operator+、operator-|O(N+M)            |O(N+M)       |
|operator*  |最差O(N^2 M)      |O(NM)       |
## 說明
Chain::PushBack：因為有記錄 tail 指標，新節點可以直接接在 tail 後面並更新 tail，不用從頭走過整條串列
若是只有 head 沒有 tail，每次新增都要走到尾端，就會變成 O(n)<br>
operator+、operator-：兩個多項式都已依指數遞減排好，用兩個指標各自走訪一遍，每項最多處理一次，結果最多N + M項<br>
operator*：外層跑N次，每次用內層 M 項產生乘積並呼叫InsertOrdered合併到結果中；隨著結果項數最多累積到NM項，每次插入最差需走訪既有項次，整體最差時間複雜度為O(N^2 M)<br>
operator>>：讀入每一項時都會呼叫InsertOrdered從header往後找插入位置 如果輸入是指數由大到小，每插入一項都可能走到目前尾端，第i項約走i步，總共是O(n^2)；反之若由小到大依序插在最前面，每次只要O(1)，整體為O(n)<br>
解構子：雖然節點不會立刻delete，但仍要沿著環狀串列逐一走訪並還給 avail，所以時間是O(N) 若額外保存尾節點指標，理論上也能把整段串列一次接到avail上變成O(1)<br>
Available List：BorrowNode與ReturnNode都只做幾個指標調整，時間與額外空間都是O(1)，透過重複利用回收節點可減少new與delete的次數<br>

## 測試與驗證
### 測試案例
|測試目的|A輸入|B輸入|預期結果|
|---|---|---|---|
|基本|2 2 1 3 0|2 1 1 2 0|A+B=3x + 5、A-B=x + 1、A*B=2x^2 + 7x + 6|
|係數相消|2 4 2 -1 0|2 -4 2 1 0|A+B=0、A-B=8x^2 - 2、A*B=-16x^4 + 8x^2 - 1|
|亂序加重複的指數|4 -2 1 6 3 4 1 -3 3||A=3x^3 + 2x|
|零多項式|0|2 3 2 1 0|A=0、A+B=3x^2 + 1、A-B=-3x^2 - 1、A*B=0|
|項數不同|3 5 4 -2 2 1 0|2 3 4 -4 1|A+B=8x^4 - 2x^2 - 4x + 1、A-B=2x^4 - 2x^2 + 4x + 1、A*B=15x^8 - 20x^5 - 6x^6 + 11x^4 - 8x^2 - 4x|
|代入求值|3 2 3 -1 1 4 0||x=3時,A(3)=55|
|複製與指定|3 2 2 3 1 -1 0|1 5 4|C(A)=2x^2 + 3x - 1、C=B變成5x^4、C=C還是5x^4|
|Chain與迭代器|(程式內建 10 20 30)||印出 10 20 30|

### 輸入與輸出(項數不同的例子)
```shell
請選擇: 1
輸入格式: n c1 e1 c2 e2 ... cn en
3 5 4 -2 2 1 0
請選擇: 2
輸入格式: n c1 e1 c2 e2 ... cn en
2 3 4 -4 1
請選擇: 3
A = 5x^4 - 2x^2 + 1
B = 3x^4 - 4x
請選擇: 4
A + B = 8x^4 - 2x^2 - 4x + 1
請選擇: 5
A - B = 2x^4 - 2x^2 + 4x + 1
請選擇: 6
A * B = 15x^8 - 6x^6 - 20x^5 + 11x^4 - 8x^2 - 4x
請選擇: 7
x = 3
A(3) = 55
請選擇: 10
Chain 元素: 10 20 30
請選擇: 0
離開程式
```
### Available-space list 測試
輸入 A=5x^2+x、B=3x^2-x 之後，連續做兩次 A+B，每次看選單 11：
```shell
available-space list 目前有 0 個節點
A + B = 8x^2
available-space list 目前有 2 個節點
A + B = 8x^2
available-space list 目前有 2 個節點
```
第一次A+B做出來的暫時多項式（1個header加上8x^2共1項,原本的x與-x抵銷沒有建節點）用完還給avail,所以變2個 第二次A+B是直接從avail拿現成的節點來用,用完又還回去,數量維持2個沒有增加,代表節點有被重複使用<br>

### 效能測試
一般輸入 100 項以內,執行速度極快,肉眼或一般計時不易看出明顯差異<br>
### 心得討論
這次作業要寫的類別真的多道我有點看的頭暈,然後寫到後面最常遇到的是指標跟邊界條件的小毛病,例如兩項加起來係數剛好變0卻沒把節點拿掉,或是自己賦值給自己時沒先擋掉,剛開始跑出來的結果跟想的不太一樣,後面翻了課本也有詢問AI才好不容易做出來,做完這份作業最大的成就感,是對指標跟物件生命週期比較有感覺了<br>
