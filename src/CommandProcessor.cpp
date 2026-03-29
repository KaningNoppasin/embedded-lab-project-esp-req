#include "CommandProcessor.h"

#include "ApiClient.h"

CommandProcessor::CommandProcessor(ApiClient &apiClient) : apiClient_(apiClient) {}

void CommandProcessor::printMenu() const {
  Serial.println();
  Serial.println("Available commands:");
  Serial.println("  help");
  Serial.println("  create-user <rfid>");
  Serial.println("  get-users");
  Serial.println("  get-user-amount <rfid>");
  Serial.println("  update-user-amount <rfid> <amount>");
  Serial.println("  delete-user <rfid>");
  Serial.println("  create-transaction <rfid> <type>");
  Serial.println("  get-transactions");
  Serial.println("  get-transactions-by-rfid-hash <rfid_hash>");
  Serial.println("  get-transaction-types");
  Serial.println();
}

bool CommandProcessor::hasRequiredArgs(int count, int required, const __FlashStringHelper *usage) const {
  if (count >= required) {
    return true;
  }

  Serial.print("Usage: ");
  Serial.println(usage);
  return false;
}

int CommandProcessor::splitArgs(String input, String args[], int maxArgs) const {
  input.trim();
  int count = 0;
  int start = 0;

  while (start < input.length() && count < maxArgs) {
    while (start < input.length() && input[start] == ' ') {
      start++;
    }

    if (start >= input.length()) {
      break;
    }

    int end = start;
    while (end < input.length() && input[end] != ' ') {
      end++;
    }

    args[count++] = input.substring(start, end);
    start = end + 1;
  }

  return count;
}

void CommandProcessor::runCommand(const String &commandLine) {
  String args[3];
  const int argCount = splitArgs(commandLine, args, 3);
  if (argCount == 0) {
    return;
  }

  const String &command = args[0];

  if (command == "help") {
    printMenu();
  } else if (command == "create-user") {
    if (!hasRequiredArgs(argCount, 2, F("create-user <rfid>"))) {
      return;
    }
    apiClient_.createUser(args[1]);
  } else if (command == "get-users") {
    apiClient_.getAllUsers();
  } else if (command == "get-user-amount") {
    if (!hasRequiredArgs(argCount, 2, F("get-user-amount <rfid>"))) {
      return;
    }
    apiClient_.getUserAmountByRfid(args[1]);
  } else if (command == "update-user-amount") {
    if (!hasRequiredArgs(argCount, 3, F("update-user-amount <rfid> <amount>"))) {
      return;
    }
    apiClient_.updateUserAmountByRfid(args[1], args[2].toInt());
  } else if (command == "delete-user") {
    if (!hasRequiredArgs(argCount, 2, F("delete-user <rfid>"))) {
      return;
    }
    apiClient_.deleteUserByRfid(args[1]);
  } else if (command == "create-transaction") {
    if (!hasRequiredArgs(argCount, 3, F("create-transaction <rfid> <type>"))) {
      return;
    }
    apiClient_.createTransaction(args[1], args[2]);
  } else if (command == "get-transactions") {
    apiClient_.getAllTransactions();
  } else if (command == "get-transactions-by-rfid-hash") {
    if (!hasRequiredArgs(argCount, 2, F("get-transactions-by-rfid-hash <rfid_hash>"))) {
      return;
    }
    apiClient_.getTransactionsByUserRfidHashed(args[1]);
  } else if (command == "get-transaction-types") {
    apiClient_.getTransactionTypes();
  } else if (command.length() > 0) {
    Serial.print("Unknown command: ");
    Serial.println(command);
    printMenu();
  }
}

void CommandProcessor::readSerialCommands() {
  while (Serial.available() > 0) {
    const char incoming = static_cast<char>(Serial.read());
    if (incoming == '\r') {
      continue;
    }

    if (incoming == '\n') {
      serialBuffer_.trim();
      if (serialBuffer_.length() > 0) {
        runCommand(serialBuffer_);
      }
      serialBuffer_ = "";
      continue;
    }

    serialBuffer_ += incoming;
  }
}
