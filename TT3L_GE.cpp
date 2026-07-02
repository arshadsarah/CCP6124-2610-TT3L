/*
    CCP6124 Object-oriented Programming and Data Structures
    Virtual Machine and Assembly Language Interpreter

    File name for submission: TT3L_GE.cpp

    Section: TT3L
    Group: E

    Important:
    This program defines its own CustomVector, CustomQueue and CustomStack classes.
    It does NOT use STL vector, STL queue or STL stack.
*/

/*
    Group Members / Contribution Notes:

    1. Afiq Rizal Bin Mohd Alim
       - Implemented the virtual machine processor components.
       - Worked on Register, GeneralRegister, SpecialRegister, FlagRegister,
         Memory, ByteHelper, and CPU.
       - Handled signed-byte wrapping, memory access, flag updates,
         and instruction execution logic inside CPU.

    2. Sarah Arshad
       - Implemented the interpreter and instruction system.
       - Worked on TextHelper, Operand, Instruction base class,
         derived instruction classes, Runner, parser, and main function.
       - Handled asm file reading, instruction decoding, polymorphic execution,
         trace output, and output file writing.

    3. Nur Aliah Athirah
       - Implemented the custom data structures required by the assignment.
       - Worked on CustomVector, CustomQueue, and CustomStack.
       - Ensured the program does not use STL vector, STL queue, or STL stack.
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <cctype>

using namespace std;

// ============================================================
// Helper classes
// ============================================================

/*
    Class: TextHelper
    Author: Sarah Arshad

    Purpose:
    Provides common string processing functions used by the interpreter.
    It trims spaces, converts text to uppercase, removes comments from asm lines,
    checks whether a string is an integer, converts strings to integers,
    and formats numbers into four-digit output form.
*/
class TextHelper {
private:
    TextHelper() {}

public:
    static string trim(const string& value) {
        size_t first = 0;
        while (first < value.size() && isspace((unsigned char)value[first])) first++;

        size_t last = value.size();
        while (last > first && isspace((unsigned char)value[last - 1])) last--;

        return value.substr(first, last - first);
    }

    static string toUpper(string value) {
        for (size_t i = 0; i < value.size(); ++i)
            value[i] = (char)toupper((unsigned char)value[i]);

        return value;
    }

    static string cutComment(const string& line) {
        size_t semi = line.find(';');
        size_t slash = line.find("//");
        size_t cut = string::npos;

        if (semi != string::npos) cut = semi;
        if (slash != string::npos && (cut == string::npos || slash < cut)) cut = slash;

        if (cut == string::npos) return trim(line);
        return trim(line.substr(0, cut));
    }

    static bool isInteger(const string& value) {
        if (value.empty()) return false;

        size_t i = (value[0] == '-' || value[0] == '+') ? 1 : 0;
        if (i == value.size()) return false;

        while (i < value.size()) {
            if (!isdigit((unsigned char)value[i])) return false;
            i++;
        }

        return true;
    }

    static int toInteger(const string& value) {
        if (!isInteger(value))
            throw runtime_error("Number expected: " + value);

        int sign = 1;
        size_t i = 0;
        int number = 0;

        if (value[0] == '-') {
            sign = -1;
            i = 1;
        } else if (value[0] == '+') {
            i = 1;
        }

        while (i < value.size()) {
            number = number * 10 + (value[i] - '0');
            i++;
        }

        return number * sign;
    }

    static string fourDigit(int value) {
        ostringstream out;
        out << setfill('0');

        if (value < 0)
            out << '-' << setw(3) << -value;
        else
            out << setw(4) << value;

        return out.str();
    }
};

/*
    Class: ByteHelper
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Handles signed-byte conversion for the virtual machine.
    The VM registers and memory use signed byte values from -128 to 127.
    This class wraps integer results into that signed-byte range.
*/
class ByteHelper {
private:
    ByteHelper() {}

public:
    static int wrap(int value) {
        int result = value % 256;

        if (result < 0) result += 256;
        if (result > 127) result -= 256;

        return result;
    }

    static int unsignedByte(int value) {
        int result = value % 256;

        if (result < 0) result += 256;

        return result;
    }
};

// ============================================================
// Custom data structures
// ============================================================

/*
    Template Class: CustomVector<T>
    Author: Nur Aliah Athirah

    Purpose:
    Custom dynamic array used instead of STL vector.
    It stores instruction pointers and memory cells.
    The array grows when more capacity is needed.
*/
template <class T>
class CustomVector {
private:
    T* items;
    int length;
    int capacity;

    void resizeStorage(int newCapacity) {
        T* nextItems = new T[newCapacity];

        for (int i = 0; i < length; ++i)
            nextItems[i] = items[i];

        delete[] items;
        items = nextItems;
        capacity = newCapacity;
    }

public:
    CustomVector(int startingCapacity = 8) {
        capacity = startingCapacity < 1 ? 8 : startingCapacity;
        length = 0;
        items = new T[capacity];
    }

    ~CustomVector() {
        delete[] items;
    }

    CustomVector(const CustomVector&) = delete;
    CustomVector& operator=(const CustomVector&) = delete;

    void pushBack(const T& value) {
        if (length >= capacity)
            resizeStorage(capacity * 2);

        items[length] = value;
        length++;
    }

    T& get(int index) {
        if (index < 0 || index >= length)
            throw runtime_error("Vector index error");

        return items[index];
    }

    const T& get(int index) const {
        if (index < 0 || index >= length)
            throw runtime_error("Vector index error");

        return items[index];
    }

    void set(int index, const T& value) {
        if (index < 0 || index >= length)
            throw runtime_error("Vector index error");

        items[index] = value;
    }

    void clear() {
        length = 0;
    }

    int size() const {
        return length;
    }
};

/*
    Template Class: CustomQueue<T>
    Author: Nur Aliah Athirah

    Purpose:
    Custom linked-list queue used instead of STL queue.
    It stores cleaned assembly lines before parsing.
    It follows FIFO order: first item inserted is the first item removed.
*/
template <class T>
class CustomQueue {
private:
    class Node {
    private:
        T value;
        Node* next;

    public:
        Node(const T& item) {
            value = item;
            next = nullptr;
        }

        T getValue() const {
            return value;
        }

        Node* getNext() const {
            return next;
        }

        void setNext(Node* node) {
            next = node;
        }
    };

    Node* frontNode;
    Node* rearNode;
    int total;

public:
    CustomQueue() {
        frontNode = nullptr;
        rearNode = nullptr;
        total = 0;
    }

    ~CustomQueue() {
        clear();
    }

    CustomQueue(const CustomQueue&) = delete;
    CustomQueue& operator=(const CustomQueue&) = delete;

    bool isEmpty() const {
        return frontNode == nullptr;
    }

    bool enqueue(const T& value) {
        Node* newNode = new Node(value);

        if (isEmpty()) {
            frontNode = newNode;
            rearNode = newNode;
        } else {
            rearNode->setNext(newNode);
            rearNode = newNode;
        }

        total++;
        return true;
    }

    T dequeue() {
        if (isEmpty())
            throw runtime_error("Queue is empty");

        Node* oldFront = frontNode;
        T value = oldFront->getValue();

        if (frontNode == rearNode) {
            frontNode = nullptr;
            rearNode = nullptr;
        } else {
            frontNode = frontNode->getNext();
        }

        oldFront->setNext(nullptr);
        delete oldFront;

        total--;
        return value;
    }

    T peekFront() const {
        if (isEmpty())
            throw runtime_error("Queue is empty");

        return frontNode->getValue();
    }

    void clear() {
        while (!isEmpty())
            dequeue();
    }

    int size() const {
        return total;
    }
};

/*
    Template Class: CustomStack<T>
    Author: Nur Aliah Athirah

    Purpose:
    Custom array-based stack used instead of STL stack.
    It is used for the VM stack and execution history.
    It follows LIFO order: last item pushed is the first item popped.
*/
template <class T>
class CustomStack {
private:
    T* items;
    int capacity;
    int top;
    bool growAllowed;

    void grow() {
        T* nextItems = new T[capacity * 2];

        for (int i = 0; i <= top; ++i)
            nextItems[i] = items[i];

        delete[] items;
        items = nextItems;
        capacity *= 2;
    }

public:
    CustomStack(int maxSize = 8, bool canGrow = false) {
        capacity = maxSize < 1 ? 8 : maxSize;
        top = -1;
        growAllowed = canGrow;
        items = new T[capacity];
    }

    ~CustomStack() {
        delete[] items;
    }

    CustomStack(const CustomStack&) = delete;
    CustomStack& operator=(const CustomStack&) = delete;

    bool isEmpty() const {
        return top < 0;
    }

    bool isFull() const {
        return top >= capacity - 1;
    }

    void push(const T& value) {
        if (isFull() && growAllowed)
            grow();

        if (isFull())
            throw runtime_error("Stack overflow");

        top++;
        items[top] = value;
    }

    T pop() {
        if (isEmpty())
            throw runtime_error("Stack underflow");

        T value = items[top];
        top--;

        return value;
    }

    T peek() const {
        if (isEmpty())
            throw runtime_error("Stack is empty");

        return items[top];
    }

    void clear() {
        top = -1;
    }

    int size() const {
        return top + 1;
    }
};

// ============================================================
// VM storage classes
// ============================================================

/*
    Class: Register
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Abstract base class for VM registers.
    It stores one signed-byte value and provides getter/setter functions.
    GeneralRegister and SpecialRegister inherit from this class.
*/
class Register {
private:
    signed char value;

public:
    Register() : value(0) {}
    virtual ~Register() {}

    virtual void setValue(int newValue) {
        value = (signed char)ByteHelper::wrap(newValue);
    }

    virtual int getValue() const {
        return (int)value;
    }

    virtual string getName() const = 0;
};

/*
    Class: GeneralRegister
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Represents one of the eight general-purpose registers R0 to R7.
    It inherits signed-byte storage behavior from Register.
*/
class GeneralRegister : public Register {
private:
    string name;

public:
    GeneralRegister() : name("R?") {}

    void setName(const string& newName) {
        name = newName;
    }

    string getName() const override {
        return name;
    }
};

/*
    Class: SpecialRegister
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Represents special VM registers such as PC and SI.
    PC stores the program counter and SI stores the stack index.
*/
class SpecialRegister : public Register {
private:
    string name;

public:
    SpecialRegister(const string& newName = "?") : name(newName) {}

    void setName(const string& newName) {
        name = newName;
    }

    string getName() const override {
        return name;
    }
};

/*
    Class: FlagRegister
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Stores and manages the four VM flags:
    Overflow Flag, Underflow Flag, Carry Flag, and Zero Flag.
    It updates flags after arithmetic or register-changing operations.
*/
class FlagRegister {
private:
    bool overflowFlag;
    bool underflowFlag;
    bool carryFlag;
    bool zeroFlag;

public:
    FlagRegister() {
        resetAll();
    }

    void resetAll() {
        overflowFlag = false;
        underflowFlag = false;
        carryFlag = false;
        zeroFlag = false;
    }

    void updateFromRawResult(int rawValue) {
        overflowFlag = rawValue > 127;
        underflowFlag = rawValue < -128;
        carryFlag = rawValue > 127 || rawValue < -128;
        zeroFlag = ByteHelper::wrap(rawValue) == 0;
    }

    void updateFromStoredValue(int storedValue) {
        overflowFlag = false;
        underflowFlag = false;
        carryFlag = false;
        zeroFlag = ByteHelper::wrap(storedValue) == 0;
    }

    void resetFlag(const string& flagName) {
        if (flagName == "OF")
            overflowFlag = false;
        else if (flagName == "UF")
            underflowFlag = false;
        else if (flagName == "CF")
            carryFlag = false;
        else if (flagName == "ZF")
            zeroFlag = false;
        else
            throw runtime_error("Unknown flag " + flagName);
    }

    int getOF() const {
        return overflowFlag ? 1 : 0;
    }

    int getUF() const {
        return underflowFlag ? 1 : 0;
    }

    int getCF() const {
        return carryFlag ? 1 : 0;
    }

    int getZF() const {
        return zeroFlag ? 1 : 0;
    }
};

/*
    Class: Memory
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Represents the VM memory of 64 signed-byte cells.
    It uses CustomVector instead of STL vector.
    It validates memory addresses from 0 to 63.
*/
class Memory {
private:
    CustomVector<signed char> cells;

    void checkAddress(int address) const {
        if (address < 0 || address > 63)
            throw runtime_error("Memory address outside 0..63");
    }

public:
    Memory() : cells(64) {
        for (int i = 0; i < 64; ++i)
            cells.pushBack(0);
    }

    void clear() {
        for (int i = 0; i < 64; ++i)
            cells.set(i, 0);
    }

    void setByte(int address, int value) {
        checkAddress(address);
        cells.set(address, (signed char)ByteHelper::wrap(value));
    }

    int getByte(int address) const {
        checkAddress(address);
        return (int)cells.get(address);
    }
};

// ============================================================
// Operand
// ============================================================

/*
    Enum: OperandKind
    Author: Sarah Arshad

    Purpose:
    Identifies the type of operand found in an assembly instruction.
    Examples include register operands, number operands, memory operands,
    flag operands, and invalid operands.
*/
enum OperandKind {
    OPERAND_REGISTER,
    OPERAND_NUMBER,
    OPERAND_MEMORY_NUMBER,
    OPERAND_MEMORY_REGISTER,
    OPERAND_FLAG,
    OPERAND_BAD
};

/*
    Class: Operand
    Author: Sarah Arshad

    Purpose:
    Stores one parsed operand from an assembly instruction.
    It records the operand type, numeric value, and original text.
    This is stronger than storing operands as plain strings.
*/
class Operand {
private:
    OperandKind kind;
    int number;
    string text;

public:
    Operand() : kind(OPERAND_BAD), number(0), text("") {}

    Operand(OperandKind k, int n, const string& t)
        : kind(k), number(n), text(t) {}

    OperandKind getKind() const {
        return kind;
    }

    int getNumber() const {
        return number;
    }

    string getText() const {
        return text;
    }
};

class CPU;

// ============================================================
// Instruction classes
// ============================================================

/*
    Class: Instruction
    Author: Sarah Arshad

    Purpose:
    Abstract base class for all assembly instructions.
    It supports polymorphism through the virtual execute() function.
*/
class Instruction {
private:
    string lineText;

public:
    Instruction(const string& line) : lineText(line) {}
    virtual ~Instruction() {}

    string getLineText() const {
        return lineText;
    }

    virtual void execute(CPU& cpu) = 0;
};

/*
    Class: ArithmeticInstruction
    Author: Sarah Arshad

    Purpose:
    Executes arithmetic commands such as ADD, SUB, MUL, DIV, INC, and DEC.
    It stores the destination register and optional source operand.
*/
class ArithmeticInstruction : public Instruction {
private:
    string command;
    int destination;
    Operand rightOperand;
    bool hasRightOperand;

public:
    ArithmeticInstruction(const string& line, const string& op, int dest, const Operand& newRightOperand)
        : Instruction(line), command(op), destination(dest),
          rightOperand(newRightOperand), hasRightOperand(true) {}

    ArithmeticInstruction(const string& line, const string& op, int dest)
        : Instruction(line), command(op), destination(dest),
          rightOperand(), hasRightOperand(false) {}

    void execute(CPU& cpu) override;
};

/*
    Class: MoveInstruction
    Author: Sarah Arshad

    Purpose:
    Executes MOV, LOAD, and STORE instructions.
    It handles data movement between registers and memory.
*/
class MoveInstruction : public Instruction {
private:
    string command;
    Operand first;
    Operand second;

public:
    MoveInstruction(const string& line, const string& op, const Operand& left, const Operand& right)
        : Instruction(line), command(op), first(left), second(right) {}

    void execute(CPU& cpu) override;
};

/*
    Class: BitInstruction
    Author: Sarah Arshad

    Purpose:
    Executes rotate and shift instructions:
    ROL, ROR, SHL, and SHR.
*/
class BitInstruction : public Instruction {
private:
    string command;
    int destination;
    int count;

public:
    BitInstruction(const string& line, const string& op, int dest, int step)
        : Instruction(line), command(op), destination(dest), count(step) {}

    void execute(CPU& cpu) override;
};

/*
    Class: IOInstruction
    Author: Sarah Arshad

    Purpose:
    Executes INPUT and DISPLAY instructions.
    INPUT reads a value from the keyboard.
    DISPLAY prints the value of a register.
*/
class IOInstruction : public Instruction {
private:
    string command;
    int registerIndex;

public:
    IOInstruction(const string& line, const string& op, int index)
        : Instruction(line), command(op), registerIndex(index) {}

    void execute(CPU& cpu) override;
};

/*
    Class: StackInstruction
    Author: Sarah Arshad

    Purpose:
    Executes PUSH and POP instructions using the VM stack.
    It also updates the SI register through the CPU.
*/
class StackInstruction : public Instruction {
private:
    string command;
    int registerIndex;

public:
    StackInstruction(const string& line, const string& op, int index)
        : Instruction(line), command(op), registerIndex(index) {}

    void execute(CPU& cpu) override;
};

/*
    Class: ResetInstruction
    Author: Sarah Arshad

    Purpose:
    Executes RESET instruction for one selected flag.
    Example: RESET CF sets the carry flag to 0.
*/
class ResetInstruction : public Instruction {
private:
    string flagName;

public:
    ResetInstruction(const string& line, const string& flag)
        : Instruction(line), flagName(flag) {}

    void execute(CPU& cpu) override;
};

// ============================================================
// CPU
// ============================================================

/*
    Class: CPU
    Author: Afiq Rizal Bin Mohd Alim

    Purpose:
    Represents the main virtual machine processor.
    It owns the data registers, PC, SI, and memory.
    It uses the flag register, VM stack, and execution history stack.
    It performs the actual execution logic for all instructions.
*/
class CPU {
private:
    GeneralRegister dataRegisters[8];
    SpecialRegister programCounter;
    SpecialRegister stackIndex;
    Memory memory;
    FlagRegister* flags;
    CustomStack<int>* vmStack;
    CustomStack<string>* history;

    void checkRegister(int index) const {
        if (index < 0 || index > 7)
            throw runtime_error("Register outside R0..R7");
    }

    int addressFromOperand(const Operand& operand) const {
        if (operand.getKind() == OPERAND_NUMBER)
            return operand.getNumber();

        if (operand.getKind() == OPERAND_MEMORY_NUMBER)
            return operand.getNumber();

        if (operand.getKind() == OPERAND_MEMORY_REGISTER)
            return getRegister(operand.getNumber());

        throw runtime_error("Address operand is invalid");
    }

    int readOperandValue(const Operand& operand) const {
        if (operand.getKind() == OPERAND_REGISTER)
            return getRegister(operand.getNumber());

        if (operand.getKind() == OPERAND_NUMBER)
            return operand.getNumber();

        if (operand.getKind() == OPERAND_MEMORY_NUMBER)
            return memory.getByte(operand.getNumber());

        if (operand.getKind() == OPERAND_MEMORY_REGISTER)
            return memory.getByte(getRegister(operand.getNumber()));

        throw runtime_error("Operand value is invalid");
    }

public:
    CPU(FlagRegister* flagStore, CustomStack<int>* stackStore, CustomStack<string>* runHistory)
        : programCounter("PC"), stackIndex("SI"), flags(flagStore),
          vmStack(stackStore), history(runHistory) {
        reset();
    }

    void reset() {
        for (int i = 0; i < 8; ++i) {
            dataRegisters[i].setName("R" + to_string(i));
            dataRegisters[i].setValue(0);
        }

        programCounter.setValue(0);
        stackIndex.setValue(0);
        memory.clear();
        flags->resetAll();
        vmStack->clear();
        history->clear();
    }

    int getRegister(int index) const {
        checkRegister(index);
        return dataRegisters[index].getValue();
    }

    void setRegisterRaw(int index, int value) {
        checkRegister(index);
        dataRegisters[index].setValue(value);
        flags->updateFromRawResult(value);
    }

    void setRegisterStored(int index, int value) {
        checkRegister(index);
        dataRegisters[index].setValue(value);
        flags->updateFromStoredValue(value);
    }

    void moveToRegister(int destination, const Operand& source) {
        if (source.getKind() == OPERAND_MEMORY_NUMBER || source.getKind() == OPERAND_MEMORY_REGISTER)
            setRegisterStored(destination, readOperandValue(source));
        else
            setRegisterRaw(destination, readOperandValue(source));
    }

    void arithmetic(const string& op, int destination, const Operand& source) {
        int left = getRegister(destination);
        int right = readOperandValue(source);
        int result = 0;

        if (op == "ADD")
            result = left + right;
        else if (op == "SUB")
            result = left - right;
        else if (op == "MUL")
            result = left * right;
        else if (op == "DIV")
            result = divide(left, right);
        else
            throw runtime_error("Arithmetic command is invalid");

        setRegisterRaw(destination, result);
    }

    int divide(int left, int right) const {
        if (right == 0)
            throw runtime_error("Division by zero");

        return left / right;
    }

    void incDec(const string& op, int destination) {
        int change = (op == "INC") ? 1 : -1;
        setRegisterRaw(destination, getRegister(destination) + change);
    }

    void rotateShift(const string& op, int destination, int count) {
        if (count < 0)
            throw runtime_error("Shift count cannot be negative");

        int bits = ByteHelper::unsignedByte(getRegister(destination));
        int result = bits;

        if (op == "ROL") {
            int step = count % 8;
            result = ((bits << step) | (bits >> (8 - step))) & 255;
        } else if (op == "ROR") {
            int step = count % 8;
            result = ((bits >> step) | (bits << (8 - step))) & 255;
        } else if (op == "SHL") {
            result = (count >= 8) ? 0 : ((bits << count) & 255);
        } else if (op == "SHR") {
            result = (count >= 8) ? 0 : ((bits >> count) & 255);
        } else {
            throw runtime_error("Shift/rotate command is invalid");
        }

        setRegisterStored(destination, ByteHelper::wrap(result));
    }

    void loadToRegister(int destination, const Operand& address) {
        setRegisterStored(destination, memory.getByte(addressFromOperand(address)));
    }

    void storeValue(const Operand& first, const Operand& second) {
        int address = 0;
        int value = 0;

        if (first.getKind() == OPERAND_REGISTER && second.getKind() != OPERAND_REGISTER) {
            value = getRegister(first.getNumber());
            address = addressFromOperand(second);
        } else {
            address = addressFromOperand(first);
            value = readOperandValue(second);
        }

        memory.setByte(address, value);
    }

    void inputToRegister(int index) {
        int value = 0;

        cout << "?";

        if (!(cin >> value))
            throw runtime_error("Input is not a number");

        setRegisterRaw(index, value);
    }

    void displayRegister(int index) const {
        cout << getRegister(index) << endl;
    }

    void pushRegister(int index) {
        vmStack->push(getRegister(index));
        stackIndex.setValue(vmStack->size());
    }

    void popRegister(int index) {
        int value = vmStack->pop();
        stackIndex.setValue(vmStack->size());
        setRegisterStored(index, value);
    }

    void resetFlag(const string& flagName) {
        flags->resetFlag(flagName);
    }

    void afterInstruction(const string& line) {
        programCounter.setValue(programCounter.getValue() + 1);
        history->push(line);
    }

    int getPC() const {
        return programCounter.getValue();
    }

    int getSI() const {
        return stackIndex.getValue();
    }

    void traceState(ostream& out) const {
        for (int i = 0; i < 8; ++i)
            out << "R" << i << "=" << getRegister(i) << " ";

        out << "PC=" << getPC() << " SI=" << getSI() << " ";
        out << "OF=" << flags->getOF() << " UF=" << flags->getUF() << " ";
        out << "CF=" << flags->getCF() << " ZF=" << flags->getZF() << endl;
    }

    string dump() const {
        ostringstream out;

        out << "#Begin#\n";
        out << "#Registers#";

        for (int i = 0; i < 8; ++i)
            out << TextHelper::fourDigit(getRegister(i)) << '#';

        out << "\n#Flags#OF#" << flags->getOF()
            << "#UF#" << flags->getUF()
            << "#CF#" << flags->getCF()
            << "#ZF#" << flags->getZF() << "#\n";

        out << "#PC#" << TextHelper::fourDigit(getPC()) << "#\n";
        out << "#Memory#\n";

        for (int row = 0; row < 8; ++row)
            outMemoryRow(out, row);

        out << "#End#\n";

        return out.str();
    }

    void outMemoryRow(ostream& out, int row) const {
        for (int col = 0; col < 8; ++col)
            out << '#' << TextHelper::fourDigit(memory.getByte(row * 8 + col));

        out << "#\n";
    }
};

// ============================================================
// Instruction execution
// ============================================================

void ArithmeticInstruction::execute(CPU& cpu) {
    if (command == "INC" || command == "DEC")
        cpu.incDec(command, destination);
    else if (hasRightOperand)
        cpu.arithmetic(command, destination, rightOperand);
    else
        throw runtime_error("Arithmetic instruction missing source");
}

void MoveInstruction::execute(CPU& cpu) {
    if (command == "MOV")
        cpu.moveToRegister(first.getNumber(), second);
    else if (command == "LOAD")
        cpu.loadToRegister(first.getNumber(), second);
    else if (command == "STORE")
        cpu.storeValue(first, second);
    else
        throw runtime_error("Move instruction command is invalid");
}

void BitInstruction::execute(CPU& cpu) {
    cpu.rotateShift(command, destination, count);
}

void IOInstruction::execute(CPU& cpu) {
    if (command == "INPUT")
        cpu.inputToRegister(registerIndex);
    else
        cpu.displayRegister(registerIndex);
}

void StackInstruction::execute(CPU& cpu) {
    if (command == "PUSH")
        cpu.pushRegister(registerIndex);
    else
        cpu.popRegister(registerIndex);
}

void ResetInstruction::execute(CPU& cpu) {
    cpu.resetFlag(flagName);
}

// ============================================================
// Runner
// ============================================================

/*
    Class: Runner
    Author: Sarah Arshad

    Purpose:
    Controls the interpreter.
    It reads the .asm file, removes comments and empty lines,
    stores program lines in a custom queue, parses instructions,
    stores instruction objects in a custom vector, and runs them using CPU.
*/
class Runner {
private:
    FlagRegister flags;
    CustomStack<int> vmStack;
    CustomStack<string> executionHistory;
    CustomQueue<string> asmLineQueue;
    CustomVector<Instruction*> instructions;
    CPU cpu;

    int splitLineWords(const string& line, string lineWords[], int limit) const {
        string fixedLine = line;

        for (size_t i = 0; i < fixedLine.size(); ++i) {
            if (fixedLine[i] == ',')
                fixedLine[i] = ' ';
        }

        stringstream input(fixedLine);
        string oneWord;
        int count = 0;

        while (input >> oneWord) {
            if (count >= limit)
                throw runtime_error("Too many words in line: " + line);

            lineWords[count] = TextHelper::toUpper(oneWord);
            count++;
        }

        return count;
    }

    Operand parseOperand(const string& wordText) const {
        if (isRegisterText(wordText))
            return Operand(OPERAND_REGISTER, wordText[1] - '0', wordText);

        if (isMemoryRegisterText(wordText))
            return Operand(OPERAND_MEMORY_REGISTER, wordText[2] - '0', wordText);

        if (isMemoryNumberText(wordText))
            return memoryNumberOperand(wordText);

        if (isFlagText(wordText))
            return Operand(OPERAND_FLAG, 0, wordText);

        if (TextHelper::isInteger(wordText))
            return Operand(OPERAND_NUMBER, TextHelper::toInteger(wordText), wordText);

        return Operand(OPERAND_BAD, 0, wordText);
    }

    bool isRegisterText(const string& wordText) const {
        return wordText.size() == 2 &&
               wordText[0] == 'R' &&
               wordText[1] >= '0' &&
               wordText[1] <= '7';
    }

    bool isMemoryRegisterText(const string& wordText) const {
        return wordText.size() == 4 &&
               wordText[0] == '[' &&
               wordText[1] == 'R' &&
               wordText[2] >= '0' &&
               wordText[2] <= '7' &&
               wordText[3] == ']';
    }

    bool isMemoryNumberText(const string& wordText) const {
        return wordText.size() >= 3 &&
               wordText[0] == '[' &&
               wordText[wordText.size() - 1] == ']';
    }

    bool isFlagText(const string& wordText) const {
        return wordText == "OF" ||
               wordText == "UF" ||
               wordText == "CF" ||
               wordText == "ZF";
    }

    Operand memoryNumberOperand(const string& wordText) const {
        string inside = wordText.substr(1, wordText.size() - 2);

        if (!TextHelper::isInteger(inside))
            return Operand(OPERAND_BAD, 0, wordText);

        return Operand(OPERAND_MEMORY_NUMBER, TextHelper::toInteger(inside), wordText);
    }

    void checkRegister(const Operand& operand, const string& line) const {
        if (operand.getKind() != OPERAND_REGISTER)
            throw runtime_error("Register expected: " + line);
    }

    void parseLine(const string& line) {
        string lineWords[4];
        int count = splitLineWords(line, lineWords, 4);

        if (count == 0)
            return;

        if (isArithmetic(lineWords[0]))
            makeArithmetic(line, lineWords, count);
        else if (lineWords[0] == "INC" || lineWords[0] == "DEC")
            makeIncDec(line, lineWords, count);
        else if (isShift(lineWords[0]))
            makeShift(line, lineWords, count);
        else if (lineWords[0] == "MOV")
            makeMove(line, lineWords, count);
        else if (lineWords[0] == "LOAD")
            makeLoad(line, lineWords, count);
        else if (lineWords[0] == "STORE")
            makeStore(line, lineWords, count);
        else if (lineWords[0] == "INPUT" || lineWords[0] == "DISPLAY")
            makeIO(line, lineWords, count);
        else if (lineWords[0] == "PUSH" || lineWords[0] == "POP")
            makeStack(line, lineWords, count);
        else if (lineWords[0] == "RESET")
            makeReset(line, lineWords, count);
        else
            throw runtime_error("Unknown command: " + line);
    }

    bool isArithmetic(const string& op) const {
        return op == "ADD" ||
               op == "SUB" ||
               op == "MUL" ||
               op == "DIV";
    }

    bool isShift(const string& op) const {
        return op == "ROL" ||
               op == "ROR" ||
               op == "SHL" ||
               op == "SHR";
    }

    bool isAddressOperand(const Operand& operand) const {
        return operand.getKind() == OPERAND_NUMBER ||
               operand.getKind() == OPERAND_MEMORY_NUMBER ||
               operand.getKind() == OPERAND_MEMORY_REGISTER;
    }

    void makeArithmetic(const string& line, string lineWords[], int count) {
        if (count != 3)
            throw runtime_error("Arithmetic syntax: " + line);

        Operand destinationOperand = parseOperand(lineWords[1]);
        Operand sourceOperand = parseOperand(lineWords[2]);

        checkRegister(destinationOperand, line);

        if (sourceOperand.getKind() != OPERAND_REGISTER &&
            sourceOperand.getKind() != OPERAND_NUMBER)
            throw runtime_error("Arithmetic source error: " + line);

        instructions.pushBack(
            new ArithmeticInstruction(line, lineWords[0], destinationOperand.getNumber(), sourceOperand)
        );
    }

    void makeIncDec(const string& line, string lineWords[], int count) {
        if (count != 2)
            throw runtime_error("INC/DEC syntax: " + line);

        Operand destinationOperand = parseOperand(lineWords[1]);
        checkRegister(destinationOperand, line);

        instructions.pushBack(
            new ArithmeticInstruction(line, lineWords[0], destinationOperand.getNumber())
        );
    }

    void makeShift(const string& line, string lineWords[], int count) {
        if (count != 3)
            throw runtime_error("Shift syntax: " + line);

        Operand destinationOperand = parseOperand(lineWords[1]);
        Operand stepOperand = parseOperand(lineWords[2]);

        checkRegister(destinationOperand, line);

        if (stepOperand.getKind() != OPERAND_NUMBER)
            throw runtime_error("Shift count error: " + line);

        instructions.pushBack(
            new BitInstruction(line, lineWords[0], destinationOperand.getNumber(), stepOperand.getNumber())
        );
    }

    void makeMove(const string& line, string lineWords[], int count) {
        if (count != 3)
            throw runtime_error("MOV syntax: " + line);

        Operand destinationOperand = parseOperand(lineWords[1]);
        Operand sourceOperand = parseOperand(lineWords[2]);

        checkRegister(destinationOperand, line);

        if (sourceOperand.getKind() == OPERAND_BAD ||
            sourceOperand.getKind() == OPERAND_FLAG)
            throw runtime_error("MOV operand error: " + line);

        instructions.pushBack(
            new MoveInstruction(line, lineWords[0], destinationOperand, sourceOperand)
        );
    }

    void makeLoad(const string& line, string lineWords[], int count) {
        if (count != 3)
            throw runtime_error("LOAD syntax: " + line);

        Operand destinationOperand = parseOperand(lineWords[1]);
        Operand addressOperand = parseOperand(lineWords[2]);

        checkRegister(destinationOperand, line);

        if (!isAddressOperand(addressOperand))
            throw runtime_error("LOAD address error: " + line);

        instructions.pushBack(
            new MoveInstruction(line, lineWords[0], destinationOperand, addressOperand)
        );
    }

    void makeStore(const string& line, string lineWords[], int count) {
        if (count != 3)
            throw runtime_error("STORE syntax: " + line);

        Operand leftOperand = parseOperand(lineWords[1]);
        Operand rightOperand = parseOperand(lineWords[2]);

        if (leftOperand.getKind() == OPERAND_BAD ||
            rightOperand.getKind() == OPERAND_BAD)
            throw runtime_error("STORE operand error: " + line);

        instructions.pushBack(
            new MoveInstruction(line, lineWords[0], leftOperand, rightOperand)
        );
    }

    void makeIO(const string& line, string lineWords[], int count) {
        if (count != 2)
            throw runtime_error("I/O syntax: " + line);

        Operand registerOperand = parseOperand(lineWords[1]);
        checkRegister(registerOperand, line);

        instructions.pushBack(
            new IOInstruction(line, lineWords[0], registerOperand.getNumber())
        );
    }

    void makeStack(const string& line, string lineWords[], int count) {
        if (count != 2)
            throw runtime_error("Stack syntax: " + line);

        Operand registerOperand = parseOperand(lineWords[1]);
        checkRegister(registerOperand, line);

        instructions.pushBack(
            new StackInstruction(line, lineWords[0], registerOperand.getNumber())
        );
    }

    void makeReset(const string& line, string lineWords[], int count) {
        if (count != 2)
            throw runtime_error("RESET syntax: " + line);

        Operand flagOperand = parseOperand(lineWords[1]);

        if (flagOperand.getKind() != OPERAND_FLAG)
            throw runtime_error("RESET flag error: " + line);

        instructions.pushBack(
            new ResetInstruction(line, flagOperand.getText())
        );
    }

public:
    Runner()
        : flags(),
          vmStack(8, false),
          executionHistory(32, true),
          asmLineQueue(),
          instructions(32),
          cpu(&flags, &vmStack, &executionHistory) {}

    ~Runner() {
        for (int i = 0; i < instructions.size(); ++i)
            delete instructions.get(i);
    }

    void loadProgram(const string& fileName) {
        ifstream file(fileName);

        if (!file)
            throw runtime_error("Cannot open asm file");

        string line;

        while (getline(file, line))
            enqueueLine(line);

        while (!asmLineQueue.isEmpty())
            parseLine(asmLineQueue.dequeue());
    }

    void enqueueLine(const string& line) {
        string clean = TextHelper::cutComment(line);

        if (!clean.empty())
            asmLineQueue.enqueue(clean);
    }

    string run(bool trace) {
        cpu.reset();

        for (int i = 0; i < instructions.size(); ++i)
            runOne(i, trace);

        return cpu.dump();
    }

    void runOne(int index, bool trace) {
        Instruction* instruction = instructions.get(index);

        if (trace)
            cout << "[" << (index + 1) << "] " << instruction->getLineText() << endl;

        instruction->execute(cpu);
        cpu.afterInstruction(instruction->getLineText());

        if (trace)
            cpu.traceState(cout);
    }
};

// ============================================================
// Main
// ============================================================

/*
    Function: main
    Author: Sarah Arshad

    Purpose:
    Program entry point.
    It asks the user for the input asm file, output file, and trace choice.
    Then it loads the program, runs the interpreter, writes the VM dump
    to the output file, and displays the same output on screen.
*/
int main() {
    string asmFile;
    string outFile;
    char traceChoice;
    bool trace = false;

    cout << "Enter asm file name: ";
    cin >> asmFile;

    cout << "Enter output file name: ";
    cin >> outFile;

    cout << "Show step by step trace? (y/n): ";
    cin >> traceChoice;

    if (traceChoice == 'y' || traceChoice == 'Y')
        trace = true;

    try {
        Runner runner;
        runner.loadProgram(asmFile);

        string result = runner.run(trace);

        ofstream output(outFile.c_str());

        if (!output)
            throw runtime_error("Cannot write output file");

        output << result;
        cout << result;
    } catch (const exception& error) {
        cerr << "Interpreter error: " << error.what() << endl;
        return 2;
    }

    return 0;
}