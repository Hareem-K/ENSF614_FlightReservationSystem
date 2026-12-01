#pragma once
#include "frs/repositories/Repositories.h"
#include <filesystem>
struct sqlite3;
struct sqlite3_stmt;
namespace frs {
class Statement {
    sqlite3* db_=nullptr; sqlite3_stmt* stmt_=nullptr;
public:
    Statement(sqlite3*,const std::string& sql);
    ~Statement();
    Statement(const Statement&)=delete;
    Statement& operator=(const Statement&)=delete;
    Statement(Statement&&) noexcept;
    Statement& bind(int,std::int64_t);
    Statement& bind(int,int);
    Statement& bind(int,double);
    Statement& bind(int,const std::string&);
    Statement& bind(int,const char*);
    Statement& bind(int,const std::optional<std::string>&);
    Statement& bindNull(int);
    bool step(); // true=row; false=done; errors throw AppError
    void run();
    Id integer(int) const;
    double real(int) const;
    std::string text(int) const;
    std::optional<std::string> optionalText(int) const;
    bool isNull(int) const;
};
class Database final : public TransactionManager {
    sqlite3* db_=nullptr; std::filesystem::path path_;
public:
    // Opening an existing DB never creates a new file accidentally.
    explicit Database(const std::filesystem::path&);
    ~Database();
    Database(const Database&)=delete;
    Database& operator=(const Database&)=delete;
    static void initialize(const std::filesystem::path&,const std::string& schema,const std::string& seed);
    Statement prepare(const std::string& sql){return Statement(db_,sql);}
    void execute(const std::string& sql);
    Id lastInsertId() const;
    int changes() const;
    std::string sqliteVersion() const;
    std::vector<std::string> verify();
    const std::filesystem::path& path() const{return path_;}
    void begin() override;
    void commit() override;
    void rollback() noexcept override;
};
} // namespace frs
