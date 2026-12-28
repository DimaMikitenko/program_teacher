// Абстрактна фабрика: драйвери баз даних.
// Клієнтський код працює лише з абстракціями DbFactory, Connection, Command, Reader.
// Конкретні драйвери (SQLite, PostgreSQL) імітують роботу, без реальних бібліотек.

#include <initializer_list>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ===== Абстрактні продукти =====

class Connection {
public:
    virtual ~Connection() = default;
    virtual void open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
};

class Reader {
public:
    virtual ~Reader() = default;
    virtual bool next() = 0;                  // переходить до наступного рядка; false, якщо рядків більше немає
    virtual std::string current() const = 0;  // повертає поточний рядок результату
};

class Command {
public:
    virtual ~Command() = default;
    virtual std::unique_ptr<Reader> execute(const std::string& sql) = 0;
};

// ===== Абстрактна фабрика =====

class DbFactory {
public:
    virtual ~DbFactory() = default;
    virtual std::unique_ptr<Connection> createConnection() = 0;
    virtual std::unique_ptr<Command> createCommand(Connection& conn) = 0;
};

// ===== Спільна реалізація Reader =====
// Обидва драйвери читають готовий список рядків, тому Reader один для всіх.

class RowsReader : public Reader {
public:
    explicit RowsReader(std::vector<std::string> rows) : rows_(std::move(rows)) {}

    bool next() override {
        if (started_) {
            ++pos_;
        } else {
            started_ = true;
        }
        return pos_ < rows_.size();
    }

    std::string current() const override { return rows_.at(pos_); }

private:
    std::vector<std::string> rows_;
    std::size_t pos_ = 0;
    bool started_ = false;
};

// ===== Сімейство SQLite =====

class SqliteConnection : public Connection {
public:
    explicit SqliteConnection(std::string file) : file_(std::move(file)) {}

    void open() override {
        open_ = true;
        std::cout << "[SQLite] Відкрито файл " << file_ << "\n";
    }

    void close() override {
        open_ = false;
        std::cout << "[SQLite] Файл закрито\n";
    }

    bool isOpen() const override { return open_; }

private:
    std::string file_;
    bool open_ = false;
};

class SqliteCommand : public Command {
public:
    explicit SqliteCommand(Connection& conn) : conn_(conn) {}

    std::unique_ptr<Reader> execute(const std::string& sql) override {
        if (!conn_.isOpen()) {
            throw std::runtime_error("[SQLite] З'єднання не відкрито");
        }
        std::cout << "[SQLite] Виконую: " << sql << "\n";
        // Імітація результату запиту
        return std::make_unique<RowsReader>(
            std::vector<std::string>{"1 | Іван", "2 | Марія"});
    }

private:
    Connection& conn_;
};

class SqliteFactory : public DbFactory {
public:
    explicit SqliteFactory(std::string file) : file_(std::move(file)) {}

    std::unique_ptr<Connection> createConnection() override {
        return std::make_unique<SqliteConnection>(file_);
    }

    std::unique_ptr<Command> createCommand(Connection& conn) override {
        return std::make_unique<SqliteCommand>(conn);
    }

private:
    std::string file_;
};

// ===== Сімейство PostgreSQL =====

class PostgresConnection : public Connection {
public:
    explicit PostgresConnection(std::string conninfo) : conninfo_(std::move(conninfo)) {}

    void open() override {
        open_ = true;
        std::cout << "[PostgreSQL] Підключено: " << conninfo_ << "\n";
    }

    void close() override {
        open_ = false;
        std::cout << "[PostgreSQL] Відключено\n";
    }

    bool isOpen() const override { return open_; }

private:
    std::string conninfo_;
    bool open_ = false;
};

class PostgresCommand : public Command {
public:
    explicit PostgresCommand(Connection& conn) : conn_(conn) {}

    std::unique_ptr<Reader> execute(const std::string& sql) override {
        if (!conn_.isOpen()) {
            throw std::runtime_error("[PostgreSQL] З'єднання не відкрито");
        }
        std::cout << "[PostgreSQL] Виконую: " << sql << "\n";
        // Імітація результату запиту
        return std::make_unique<RowsReader>(
            std::vector<std::string>{"1 | Олег", "2 | Софія", "3 | Андрій"});
    }

private:
    Connection& conn_;
};

class PostgresFactory : public DbFactory {
public:
    explicit PostgresFactory(std::string conninfo) : conninfo_(std::move(conninfo)) {}

    std::unique_ptr<Connection> createConnection() override {
        return std::make_unique<PostgresConnection>(conninfo_);
    }

    std::unique_ptr<Command> createCommand(Connection& conn) override {
        return std::make_unique<PostgresCommand>(conn);
    }

private:
    std::string conninfo_;
};

// ===== Вибір фабрики за назвою =====
// Тільки тут видно конкретні класи. Решта коду працює з DbFactory.

std::unique_ptr<DbFactory> makeFactory(const std::string& kind) {
    if (kind == "sqlite") {
        return std::make_unique<SqliteFactory>("shop.db");
    }
    if (kind == "postgres") {
        return std::make_unique<PostgresFactory>("host=localhost dbname=shop");
    }
    throw std::invalid_argument("Невідомий драйвер: " + kind);
}

// ===== Клієнтський код =====
// Не знає, яка база даних використовується. Працює лише з абстракціями.

void printUsers(DbFactory& factory) {
    auto conn = factory.createConnection();
    conn->open();

    auto cmd = factory.createCommand(*conn);
    auto reader = cmd->execute("SELECT id, name FROM users");
    while (reader->next()) {
        std::cout << "  " << reader->current() << "\n";
    }

    conn->close();
}

int main() {
    for (const std::string kind : {"sqlite", "postgres"}) {
        std::cout << "== " << kind << " ==\n";
        auto factory = makeFactory(kind);
        printUsers(*factory);
        std::cout << "\n";
    }
}
