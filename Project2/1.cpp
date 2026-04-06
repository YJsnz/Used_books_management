#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
#include <opencv2/opencv.hpp>
#include <zbar.h>

using namespace std;
using namespace cv;

class User {
public:
    string id;
    string password;
    string role; // "seller" or "buyer"

    User(string id = "", string password = "", string role = "") : id(id), password(password), role(role) {}
};

class Book {
public:
    string isbn;
    string title;
    float price;
    int condition; // 1-5
    string status; // "未售" or "已售"
    string sellerId; // 卖家ID

    Book(string isbn = "", string title = "", float price = 0, int condition = 0, string status = "未售", string sellerId = "")
        : isbn(isbn), title(title), price(price), condition(condition), status(status), sellerId(sellerId) {}

    bool validateISBN() {
        if (isbn.length() != 13) return false;
        for (char c : isbn) {
            if (!isdigit(c)) return false;
        }
        return true;
    }
};

class Transaction {
public:
    string orderId;
    string isbn;
    string buyerId;
    float price;
    string sellerId; // 卖家ID

    Transaction(string orderId = "", string isbn = "", string buyerId = "", float price = 0, string sellerId = "")
        : orderId(orderId), isbn(isbn), buyerId(buyerId), price(price), sellerId(sellerId) {}

    void createOrder(const Book& book, const User& buyer) {
        orderId = "ORDER" + to_string(time(0));
        isbn = book.isbn;
        buyerId = buyer.id;
        price = book.price;
        sellerId = book.sellerId; // 获取书籍的卖家ID

        ofstream ordersFile("orders.csv", ios::app);
        if (ordersFile.is_open()) {
            ordersFile << orderId << ","
                << isbn << ","
                << buyerId << ","
                << price << ","
                << sellerId << endl;
            ordersFile.close();
        }
    }
};

class RatingSystem {
public:
    static void addRating(const string& sellerId, float rating) {
        ifstream ratingsFile("ratings.csv");
        map<string, float> sellerRatings;

        if (ratingsFile.is_open()) {
            string line;
            while (getline(ratingsFile, line)) {
                stringstream ss(line);
                string sId;
                float r;
                getline(ss, sId, ',');
                ss >> r;
                sellerRatings[sId] = r;
            }
            ratingsFile.close();
        }

        sellerRatings[sellerId] = rating;

        ofstream updatedRatingsFile("ratings.csv");
        if (updatedRatingsFile.is_open()) {
            for (const auto& pair : sellerRatings) {
                updatedRatingsFile << pair.first << "," << pair.second << endl;
            }
            updatedRatingsFile.close();
        }
    }

    static void displayRanking() {
        map<string, float> sellerRatings;
        ifstream ratingsFile("ratings.csv");

        if (ratingsFile.is_open()) {
            string line;
            while (getline(ratingsFile, line)) {
                stringstream ss(line);
                string sellerId;
                float rating;
                getline(ss, sellerId, ',');
                ss >> rating;
                sellerRatings[sellerId] = rating;
            }
            ratingsFile.close();
        }

        // 按评分从高到低排序
        vector<pair<string, float>> sortedRatings(sellerRatings.begin(), sellerRatings.end());
        sort(sortedRatings.begin(), sortedRatings.end(), [](const pair<string, float>& a, const pair<string, float>& b) {
            return a.second > b.second;
            });

        cout << "\n===== 信用排行 =====" << endl;
        for (const auto& pair : sortedRatings) {
            cout << "卖家ID: " << pair.first << ", 平均分: " << fixed << setprecision(1) << pair.second << endl;
        }
    }
};

class CampusBookTradingPlatform {
private:
    User currentUser;
    vector<User> users;

    void loadUsers() {
        ifstream usersFile("users.csv");
        if (!usersFile.is_open()) return;

        string line;
        while (getline(usersFile, line)) {
            stringstream ss(line);
            string id, password, role;
            getline(ss, id, ',');
            getline(ss, password, ',');
            getline(ss, role, ',');
            users.push_back(User(id, password, role));
        }
        usersFile.close();
    }

    void saveUser(const User& user) {
        ofstream usersFile("users.csv", ios::app);
        if (usersFile.is_open()) {
            usersFile << user.id << "," << user.password << "," << user.role << endl;
            usersFile.close();
        }
    }

    User* findUser(const string& id) {
        for (auto& user : users) {
            if (user.id == id) {
                return &user;
            }
        }
        return nullptr;
    }

    void displayMainMenu() {
        cout << "\n===== 校园二手书交易平台 =====" << endl;
        cout << "1. 我要买书" << endl;
        cout << "2. 我要卖书" << endl;
        cout << "3. 查看市场" << endl;
        cout << "4. 订单评价" << endl;
        cout << "5. 信用排行" << endl;
        cout << "6. 退出系统" << endl;
        cout << "请选择操作: ";
    }

    void displayUserMenu() {
        if (currentUser.role == "seller") {
            cout << "\n===== 卖家菜单 =====" << endl;
            cout << "1. 我要发布书籍" << endl;
            cout << "2. 查看订单" << endl;
            cout << "3. 退出账号" << endl;
            cout << "请选择操作: ";
        }
        else {
            cout << "\n===== 买家菜单 =====" << endl;
            cout << "1. 我要买书" << endl;
            cout << "2. 查看市场" << endl;
            cout << "3. 订单评价" << endl;
            cout << "4. 信用排行" << endl;
            cout << "5. 退出账号" << endl;
            cout << "请选择操作: ";
        }
    }

    void publishBook() {
        Book book;
        cout << "发布新书籍" << endl;
        cout << "请输入ISBN: ";
        cin >> book.isbn;

        if (book.validateISBN()) {
            vector<Book> books;
            ifstream bookFile("books.csv");
            if (bookFile.is_open()) {
                string line;
                while (getline(bookFile, line)) {
                    stringstream ss(line);
                    string isbn, title, status, sellerId;
                    float price;
                    int condition;
                    getline(ss, isbn, ',');
                    getline(ss, title, ',');
                    ss >> price;
                    ss.ignore();
                    ss >> condition;
                    ss.ignore();
                    getline(ss, status, ',');
                    getline(ss, sellerId, ',');
                    books.push_back(Book(isbn, title, price, condition, status, sellerId));
                }
                bookFile.close();
            }

            for (const auto& b : books) {
                if (b.isbn == book.isbn) {
                    cout << "书籍已录入!" << endl;
                    return;
                }
            }

            cout << "请输入书名: ";
            cin.ignore();
            getline(cin, book.title);
            cout << "请输入价格: ";
            cin >> book.price;
            cout << "请输入新旧程度 (1-5): ";
            cin >> book.condition;
            book.sellerId = currentUser.id; // 设置当前登录卖家ID

            ofstream booksFile("books.csv", ios::app);
            if (booksFile.is_open()) {
                booksFile << book.isbn << ","
                    << book.title << ","
                    << book.price << ","
                    << book.condition << ","
                    << book.status << ","
                    << book.sellerId << endl;
                booksFile.close();
                cout << "书籍发布成功!" << endl;
            }
        }
        else {
            cout << "ISBN格式不正确!" << endl;
        }
    }

    void viewOrders() {
        vector<Transaction> sellerOrders;
        ifstream ordersFile("orders.csv");
        if (!ordersFile.is_open()) {
            cout << "订单文件打开失败!" << endl;
            return;
        }

        string line;
        while (getline(ordersFile, line)) {
            stringstream ss(line);
            string orderId, isbn, buyerId, sellerId;
            float price;
            getline(ss, orderId, ',');
            getline(ss, isbn, ',');
            getline(ss, buyerId, ',');
            ss >> price;
            ss.ignore();
            getline(ss, sellerId, ',');

            if (sellerId == currentUser.id) { // 只显示当前登录卖家的订单
                sellerOrders.push_back(Transaction(orderId, isbn, buyerId, price, sellerId));
            }
        }
        ordersFile.close();

        if (sellerOrders.empty()) {
            cout << "您还没有订单!" << endl;
        }
        else {
            cout << "\n===== 我的订单 =====" << endl;
            cout << "订单ID\t\t买家ID\t\tISBN\t\t成交价" << endl;
            for (const auto& order : sellerOrders) {
                cout << order.orderId << "\t"
                    << order.buyerId << "\t"
                    << order.isbn << "\t"
                    << order.price << endl;
            }
        }
    }

    void displayMarket() {
        vector<Book> books;
        ifstream bookFile("books.csv");
        if (!bookFile.is_open()) return;

        string line;
        while (getline(bookFile, line)) {
            stringstream ss(line);
            string isbn, title, status, sellerId;
            float price;
            int condition;
            getline(ss, isbn, ',');
            getline(ss, title, ',');
            ss >> price;
            ss.ignore();
            ss >> condition;
            ss.ignore();
            getline(ss, status, ',');
            getline(ss, sellerId, ',');

            books.push_back(Book(isbn, title, price, condition, status, sellerId));
        }
        bookFile.close();

        if (books.empty()) {
            cout << "市场上暂无书籍!" << endl;
        }
        else {
            cout << "\n===== 市场书籍 =====" << endl;
            cout << "ISBN\t\t书名\t\t价格\t新旧程度\t状态\t\t卖家ID" << endl;
            for (const auto& book : books) {
                cout << book.isbn << "\t"
                    << book.title.substr(0, 10) << "\t"
                    << book.price << "\t"
                    << book.condition << "\t\t"
                    << book.status << "\t"
                    << book.sellerId << endl;
            }
        }
    }

    void evaluateOrder() {
        string orderId;
        cout << "请输入订单ID进行评价: ";
        cin >> orderId;

        float rating;
        cout << "请输入评分 (1-5星): ";
        cin >> rating;

        while (rating < 1 || rating > 5) {
            cout << "评分必须在1-5之间，请重新输入: ";
            cin >> rating;
        }

        // 在实际应用中，这里需要根据订单ID找到对应的卖家ID
        // 这里简化处理，直接输入卖家ID
        string sellerId;
        cout << "请输入卖家ID: ";
        cin >> sellerId;

        RatingSystem::addRating(sellerId, rating);
        cout << "评价已提交!" << endl;
    }

    void searchBooksByKeyword(const string& keyword) {
        vector<Book> books;
        ifstream bookFile("books.csv");
        if (!bookFile.is_open()) return;

        string line;
        while (getline(bookFile, line)) {
            stringstream ss(line);
            string isbn, title, status, sellerId;
            float price;
            int condition;
            getline(ss, isbn, ',');
            getline(ss, title, ',');
            ss >> price;
            ss.ignore();
            ss >> condition;
            ss.ignore();
            getline(ss, status, ',');
            getline(ss, sellerId, ',');

            if (title.find(keyword) != string::npos) { // 模糊搜索
                books.push_back(Book(isbn, title, price, condition, status, sellerId));
            }
        }
        bookFile.close();

        if (books.empty()) {
            cout << "没有找到匹配的书籍!" << endl;
        }
        else {
            cout << "\n===== 搜索图片搜索 =====" << endl;
            cout << "ISBN\t\t书名\t\t价格\t新旧程度\t状态" << endl;
            for (const auto& book : books) {
                cout << book.isbn << "\t"
                    << book.title.substr(0, 10) << "\t"
                    << book.price << "\t"
                    << book.condition << "\t\t"
                    << book.status << endl;
            }
        }
    }

    void searchBooksByPriceRange(float minPrice, float maxPrice) {
        vector<Book> books;
        ifstream bookFile("books.csv");
        if (!bookFile.is_open()) return;

        string line;
        while (getline(bookFile, line)) {
            stringstream ss(line);
            string isbn, title, status, sellerId;
            float price;
            int condition;
            getline(ss, isbn, ',');
            getline(ss, title, ',');
            ss >> price;
            ss.ignore();
            ss >> condition;
            ss.ignore();
            getline(ss, status, ',');
            getline(ss, sellerId, ',');

            if (price >= minPrice && price <= maxPrice) { // 价格筛选
                books.push_back(Book(isbn, title, price, condition, status, sellerId));
            }
        }
        bookFile.close();

        if (books.empty()) {
            cout << "没有找到符合条件的书籍!" << endl;
        }
        else {
            cout << "\n===== 价格筛选结果 =====" << endl;
            cout << "ISBN\t\t书名\t\t价格\t新旧程度\t状态" << endl;
            for (const auto& book : books) {
                cout << book.isbn << "\t"
                    << book.title.substr(0, 10) << "\t"
                    << book.price << "\t"
                    << book.condition << "\t\t"
                    << book.status << endl;
            }
        }
    }

    void buyBook(const string& isbn) {
        vector<Book> books;
        ifstream bookFile("books.csv");
        if (!bookFile.is_open()) {
            cout << "书籍文件打开失败!" << endl;
            return;
        }

        string line;
        bool bookFound = false;
        while (getline(bookFile, line)) {
            stringstream ss(line);
            string bookIsbn, title, status, sellerId;
            float price;
            int condition;
            getline(ss, bookIsbn, ',');
            getline(ss, title, ',');
            ss >> price;
            ss.ignore();
            ss >> condition;
            ss.ignore();
            getline(ss, status, ',');
            getline(ss, sellerId, ',');

            if (bookIsbn == isbn && status == "未售") {
                // 更新书籍状态为已售
                status = "已售";
                bookFound = true;
                // 创建订单
                Transaction transaction;
                transaction.createOrder(Book(bookIsbn, title, price, condition, status, sellerId), currentUser);
                // 输出订单信息
                cout << "购买成功！订单号: " << transaction.orderId << ", 书名: " << title << endl;
            }
            books.push_back(Book(bookIsbn, title, price, condition, status, sellerId));
        }
        bookFile.close();

        if (bookFound) {
            // 重新写入书籍文件
            ofstream updatedBookFile("books.csv");
            if (updatedBookFile.is_open()) {
                for (const auto& book : books) {
                    updatedBookFile << book.isbn << ","
                        << book.title << ","
                        << book.price << ","
                        << book.condition << ","
                        << book.status << ","
                        << book.sellerId << endl;
                }
                updatedBookFile.close();
            }
        }
        else {
            cout << "未找到可购买的书籍或书籍已售出!" << endl;
        }
    }

    string scanISBNWithCamera() {
        VideoCapture cap(0); // 打开默认摄像头
        if (!cap.isOpened()) {
            cerr << "无法打开摄像头!" << endl;
            return "";
        }

        Mat frame;
        zbar::ImageScanner scanner;
        scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);

        string isbn = "";
        bool found = false;

        while (!found) {
            cap >> frame;
            if (frame.empty()) break;

            // 转换为灰度图像
            Mat gray;
            cvtColor(frame, gray, COLOR_BGR2GRAY);

            // 创建zbar图像
            zbar::Image zbarImage(gray.cols, gray.rows, "Y800", gray.data, gray.total());

            // 扫描图像
            int n = scanner.scan(zbarImage);

            // 处理结果
            for (zbar::Image::SymbolIterator symbol = zbarImage.symbol_begin(); symbol != zbarImage.symbol_end(); ++symbol) {
                if (symbol->get_type() == zbar::ZBAR_EAN13) { // ISBN-13通常使用EAN-13条形码
                    isbn = symbol->get_data();
                    found = true;
                    break;
                }
            }

            // 显示摄像头画面
            imshow("ISBN Scanner", frame);

            // 按下'q'键退出
            if (waitKey(30) == 'q') {
                break;
            }
        }

        cap.release();
        destroyAllWindows();
        return isbn;
    }

public:
    void run() {
        loadUsers();

        while (true) {
            cout << "\n===== 欢迎来到校园二手书交易平台 =====" << endl;
            cout << "1. 登录" << endl;
            cout << "2. 注册" << endl;
            cout << "3. 退出系统" << endl;
            cout << "请选择操作: ";

            int choice;
            cin >> choice;

            if (choice == 1) {
                if (loginUser()) {
                    // 登录成功后的操作
                    while (true) {
                        if (currentUser.role == "seller") {
                            cout << "\n===== 卖家菜单 =====" << endl;
                            cout << "1. 我要发布书籍" << endl;
                            cout << "2. 查看订单" << endl;
                            cout << "3. 退出账号" << endl;
                            cout << "请选择操作: ";
                            int sellerChoice;
                            cin >> sellerChoice;

                            if (sellerChoice == 1) {
                                publishBook();
                            }
                            else if (sellerChoice == 2) {
                                viewOrders(); // 调用查看订单功能
                            }
                            else if (sellerChoice == 3) {
                                currentUser = User();
                                cout << "已退出账号" << endl;
                                break;
                            }
                            else {
                                cout << "无效选择!" << endl;
                            }
                        }
                        else {
                            // 买家菜单
                            cout << "\n===== 买家菜单 =====" << endl;
                            cout << "1. 我要买书" << endl;
                            cout << "2. 查看市场" << endl;
                            cout << "3. 订单评价" << endl;
                            cout << "4. 信用排行" << endl;
                            cout << "5. 退出账号" << endl;
                            cout << "请选择操作: ";
                            int buyerChoice;
                            cin >> buyerChoice;

                            if (buyerChoice == 1) {
                                cout << "选择买书功能" << endl;
                                cout << "1. 模糊搜索" << endl;
                                cout << "2. 价格筛选" << endl;
                                cout << "请选择搜索方式: ";
                                int searchChoice;
                                cin >> searchChoice;

                                if (searchChoice == 1) {
                                    cout << "请输入关键词: ";
                                    string keyword;
                                    cin >> keyword;
                                    searchBooksByKeyword(keyword);
                                }
                                else if (searchChoice == 2) {
                                    cout << "请输入价格区间 (最低价 最高价): ";
                                    float minPrice, maxPrice;
                                    cin >> minPrice >> maxPrice;
                                    searchBooksByPriceRange(minPrice, maxPrice);
                                }
                                else {
                                    cout << "无效选择!" << endl;
                                }

                                // 选择购买书籍
                                cout << "请输入要购买的书籍ISBN (或选择扫描ISBN):" << endl;
                                cout << "1. 手动输入ISBN" << endl;
                                cout << "2. 扫描ISBN" << endl;
                                cout << "请选择: ";
                                int isbnChoice;
                                cin >> isbnChoice;

                                string isbn;
                                if (isbnChoice == 1) {
                                    cout << "请输入ISBN: ";
                                    cin >> isbn;
                                }
                                else if (isbnChoice == 2) {
                                    isbn = scanISBNWithCamera();
                                    if (isbn.empty()) {
                                        cout << "扫描失败或未找到ISBN码!" << endl;
                                        continue;
                                    }
                                    cout << "扫描到的ISBN: " << isbn << endl;
                                }
                                else {
                                    cout << "无效选择!" << endl;
                                    continue;
                                }

                                buyBook(isbn);

                            }
                            else if (buyerChoice == 2) {
                                displayMarket();
                            }
                            else if (buyerChoice == 3) {
                                evaluateOrder();
                            }
                            else if (buyerChoice == 4) {
                                RatingSystem::displayRanking();
                            }
                            else if (buyerChoice == 5) {
                                currentUser = User();
                                cout << "已退出账号" << endl;
                                break;
                            }
                            else {
                                cout << "无效选择!" << endl;
                            }
                        }
                    }
                }
            }
            else if (choice == 2) {
                registerUser();
                loadUsers(); // 重新加载用户信息
            }
            else if (choice == 3) {
                cout << "感谢使用校园二手书交易平台，再见!" << endl;
                return;
            }
            else {
                cout << "无效选择，请重新输入!" << endl;
            }
        }
    }

    void registerUser() {
        string id, password, confirmPassword, role;
        cout << "注册新账号" << endl;
        cout << "请输入账号ID: ";
        cin >> id;
        cout << "请输入密码: ";
        cin >> password;
        cout << "请再次输入密码: ";
        cin >> confirmPassword;
        cout << "请选择角色 (seller/buyer): ";
        cin >> role;

        if (password != confirmPassword) {
            cout << "两次输入的密码不一致!" << endl;
            return;
        }

        if (findUser(id)) {
            cout << "账号已存在!" << endl;
            return;
        }

        saveUser(User(id, password, role));
        cout << "注册成功!" << endl;
    }

    bool loginUser() {
        string id, password;
        cout << "登录账号" << endl;
        cout << "请输入账号ID: ";
        cin >> id;
        cout << "请输入密码: ";
        cin >> password;

        User* user = findUser(id);
        if (user && user->password == password) {
            currentUser = *user;
            cout << "登录成功，欢迎 " << currentUser.id << " !" << endl;
            return true;
        }
        else {
            cout << "账号或密码错误!" << endl;
            return false;
        }
    }
};

int main() {
    CampusBookTradingPlatform platform;
    platform.run();
    return 0;
}