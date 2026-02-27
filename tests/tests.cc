#ifndef CATCH_CONFIG_MAIN
#  define CATCH_CONFIG_MAIN
#endif

#include "atm.hpp"
#include "catch.hpp"

/////////////////////////////////////////////////////////////////////////////////////////////
//                             Helper Definitions //
/////////////////////////////////////////////////////////////////////////////////////////////

bool CompareFiles(const std::string& p1, const std::string& p2) {
  std::ifstream f1(p1);
  std::ifstream f2(p2);

  if (f1.fail() || f2.fail()) {
    return false;  // file problem
  }

  std::string f1_read;
  std::string f2_read;
  while (f1.good() || f2.good()) {
    f1 >> f1_read;
    f2 >> f2_read;
    if (f1_read != f2_read || (f1.good() && !f2.good()) ||
        (!f1.good() && f2.good()))
      return false;
  }
  return true;
}

/////////////////////////////////////////////////////////////////////////////////////////////
// Test Cases
/////////////////////////////////////////////////////////////////////////////////////////////

TEST_CASE("Example: Create a new account", "[ex-1]") {
  Atm atm;
  atm.RegisterAccount(12345678, 1234, "Sam Sepiol", 300.30);
  auto accounts = atm.GetAccounts();
  REQUIRE(accounts.contains({12345678, 1234}));
  REQUIRE(accounts.size() == 1);

  Account sam_account = accounts[{12345678, 1234}];
  REQUIRE(sam_account.owner_name == "Sam Sepiol");
  REQUIRE(sam_account.balance == 300.30);

  auto transactions = atm.GetTransactions();
  REQUIRE(accounts.contains({12345678, 1234}));
  REQUIRE(accounts.size() == 1);
  std::vector<std::string> empty;
  REQUIRE(transactions[{12345678, 1234}] == empty);
}

TEST_CASE("Example: Simple widthdraw", "[ex-2]") {
  Atm atm;
  atm.RegisterAccount(12345678, 1234, "Sam Sepiol", 300.30);
  atm.WithdrawCash(12345678, 1234, 20);
  auto accounts = atm.GetAccounts();
  Account sam_account = accounts[{12345678, 1234}];

  REQUIRE(sam_account.balance == 280.30);
}

TEST_CASE("Example: Print Prompt Ledger", "[ex-3]") {
  Atm atm;
  atm.RegisterAccount(12345678, 1234, "Sam Sepiol", 300.30);
  auto& transactions = atm.GetTransactions();
  transactions[{12345678, 1234}].push_back(
      "Withdrawal - Amount: $200.40, Updated Balance: $99.90");
  transactions[{12345678, 1234}].push_back(
      "Deposit - Amount: $40000.00, Updated Balance: $40099.90");
  transactions[{12345678, 1234}].push_back(
      "Deposit - Amount: $32000.00, Updated Balance: $72099.90");
  atm.PrintLedger("./prompt.txt", 12345678, 1234);
  REQUIRE(CompareFiles("./ex-1.txt", "./prompt.txt"));
}


TEST_CASE("Register: duplicate account should throw", "[register-1]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "John Doe", 500.0);
    atm.RegisterAccount(22222222, 2222, "Jane Doe", 100.0);

  bool threw = false;
  try {
      atm.RegisterAccount(11111111, 1111, "John Doe Again", 999.0);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Register: check that both accounts exist after two registers", "[register-2]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Alice", 100.0);
  atm.RegisterAccount(22222222, 2222, "Bob", 200.0);

  auto accts = atm.GetAccounts();
  REQUIRE(accts.size() == 2);
  REQUIRE(accts[{11111111, 1111}].owner_name == "Alice");
  REQUIRE(accts[{22222222, 2222}].owner_name == "Bob");
}

TEST_CASE("Register: transactions vector should be empty for new account", "[register-3]") {
    Atm atm;
    atm.RegisterAccount(55555555, 5555, "Eve", 0.0);
    auto trans = atm.GetTransactions();
    std::vector<std::string> nothing;
    REQUIRE(trans[{55555555, 5555}] == nothing);
}


TEST_CASE("Withdraw: basic withdraw updates balance", "[withdraw-1]") {
    Atm atm;
    atm.RegisterAccount(11111111, 1111, "Test Guy", 500.0);
    atm.WithdrawCash(11111111, 1111, 100.0);

    double bal = atm.CheckBalance(11111111, 1111);
    REQUIRE(bal == 400.0);
}

TEST_CASE("Withdraw: nonexistent account throws invalid_argument", "[withdraw-2]") {
  Atm atm;
  bool threw = false;
  try {
    atm.WithdrawCash(99999999, 9999, 50.0);
  } catch(std::invalid_argument& e) {
      threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Withdraw: negative amount throws invalid_argument", "[withdraw-3]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Test", 500.0);

    bool threw = false;
  try {
    atm.WithdrawCash(11111111, 1111, -50.0);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Withdraw: overdraft throws runtime_error", "[withdraw-4]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Broke Person", 100.0);

  bool threw = false;
  try {
      atm.WithdrawCash(11111111, 1111, 200.0);
  } catch (std::runtime_error& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Withdraw: exact balance withdraw should work", "[withdraw-5]") {
  Atm atm;
    atm.RegisterAccount(11111111, 1111, "Exact", 100.0);
  atm.WithdrawCash(11111111, 1111, 100.0);
  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 0.0);
}

TEST_CASE("Withdraw: creates a transaction record", "[withdraw-6]") {
    Atm atm;
    atm.RegisterAccount(11111111, 1111, "Logger", 500.0);
    atm.WithdrawCash(11111111, 1111, 50.0);
    auto trans = atm.GetTransactions();
    REQUIRE(trans[{11111111, 1111}].size() == 1);
}

TEST_CASE("Withdraw: wrong pin throws invalid_argument", "[withdraw-7]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Secure", 500.0);
  bool threw = false;
  try {
    atm.WithdrawCash(11111111, 9999, 10.0);
  } catch (std::invalid_argument& e) {
      threw = true;
  }
  REQUIRE(threw == true);
}


TEST_CASE("Deposit: basic deposit updates balance", "[deposit-1]") {
  Atm atm;
    atm.RegisterAccount(11111111, 1111, "Saver", 100.0);
  atm.DepositCash(11111111, 1111, 50.0);

  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 150.0);
}

TEST_CASE("Deposit: nonexistent account throws invalid_argument", "[deposit-2]") {
  Atm atm;
    bool threw = false;
  try {
    atm.DepositCash(99999999, 9999, 100.0);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Deposit: negative amount throws invalid_argument", "[deposit-3]") {
    Atm atm;
  atm.RegisterAccount(11111111, 1111, "Test", 500.0);

  bool threw = false;
    try {
    atm.DepositCash(11111111, 1111, -100.0);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("Deposit: creates a transaction record", "[deposit-4]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Logger", 100.0);
    atm.DepositCash(11111111, 1111, 200.0);
  auto trans = atm.GetTransactions();
  REQUIRE(trans[{11111111, 1111}].size() == 1);
}

TEST_CASE("Deposit: wrong pin throws invalid_argument", "[deposit-5]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Secure", 500.0);
  bool threw = false;
  try {
      atm.DepositCash(11111111, 7777, 100.0);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
    REQUIRE(threw == true);
}

TEST_CASE("Deposit: zero deposit should work", "[deposit-6]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Zero", 500.0);
  atm.DepositCash(11111111, 1111, 0.0);
  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 500.0);
}


TEST_CASE("PrintLedger: nonexistent account throws invalid_argument", "[ledger-1]") {
  Atm atm;

  bool threw = false;
  try {
    atm.PrintLedger("./doesntmatter.txt", 99999999, 9999);
  } catch (std::invalid_argument& e) {
      threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("PrintLedger: wrong pin throws invalid_argument", "[ledger-2]") {
    Atm atm;
  atm.RegisterAccount(11111111, 1111, "Ledger Test", 500.0);
  bool threw = false;
  try {
    atm.PrintLedger("./test.txt", 11111111, 9999);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("CheckBalance: nonexistent account throws", "[check-1]") {
  Atm atm;
  bool threw = false;
  try {
      atm.CheckBalance(88888888, 8888);
  } catch (std::invalid_argument& e) {
    threw = true;
  }
  REQUIRE(threw == true);
}

TEST_CASE("CheckBalance: returns correct balance", "[check-2]") {
    Atm atm;
    atm.RegisterAccount(11111111, 1111, "Checker", 123.45);
  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 123.45);
}

TEST_CASE("Withdraw: multiple withdrawals update correctly", "[withdraw-8]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Multi", 1000.0);
    atm.WithdrawCash(11111111, 1111, 100.0);
  atm.WithdrawCash(11111111, 1111, 200.0);
  atm.WithdrawCash(11111111, 1111, 300.0);

  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 400.0);

  auto trans = atm.GetTransactions();
    REQUIRE(trans[{11111111, 1111}].size() == 3);
}

TEST_CASE("Deposit: multiple deposits update correctly", "[deposit-7]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Multi", 0.0);
  atm.DepositCash(11111111, 1111, 100.0);
    atm.DepositCash(11111111, 1111, 200.0);

  double bal = atm.CheckBalance(11111111, 1111);
  REQUIRE(bal == 300.0);
}

TEST_CASE("Mixed: withdraw then deposit", "[mixed-1]") {
  Atm atm;
  atm.RegisterAccount(11111111, 1111, "Mixer", 500.0);
  atm.WithdrawCash(11111111, 1111, 200.0);
    atm.DepositCash(11111111, 1111, 100.0);

  double bal = atm.CheckBalance(11111111, 1111);
    REQUIRE(bal == 400.0);
}