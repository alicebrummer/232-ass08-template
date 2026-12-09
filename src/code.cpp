// ============================================================
// CSCI 232 Assignment 08 – Binary Tree: Text Views and Binary Files
// Student Implementation
// ============================================================

#include "code.hpp"
#include <cstring>
#include <format>
#include <queue>
#include <stack>
// Uncomment the author block below and fill in your name:

std::string AUTHOR_NAME       = "Alice Brummer";
std::string AUTHOR_AUTHORSHIP = "I acknowledge that I have worked on this "
"assignment independently, except where explicitly noted and referenced. "
"Any collaboration or use of external resources has been properly cited. "
"I am fully aware of the consequences of academic dishonesty and agree "
"to abide by the university's academic integrity policy.";

// ===== BEGIN PART 1 (do not remove this marker) =====
// ============================================================
// PART 1: Text views of the tree
// ============================================================
// Return std::string, never print. Build text with std::format, std::to_string and +=.

/// Public entry point: check indent, create the result string, call sidewaysFrom.
/// Throws std::invalid_argument if indent is negative.
std::string BinaryTree::formatSideways(int indent) const
{
    if (indent < 0) throw std::invalid_argument("formatSideways: indent must not be negative");

    std::string out;
    sidewaysFrom(rootPtr, 0, indent, out);
    return out;
}

/// Recursive helper: right subtree first, then the node, then the left subtree.
/// A node at depth 'depth' is printed as  (depth * indent spaces) + "--> " + value + "\n".
void BinaryTree::sidewaysFrom(const TreeNode *node, int depth, int indent, std::string &out)
{
    if (node == nullptr) return;

    sidewaysFrom(node->rightPtr, depth + 1, indent, out);
    out += std::string(depth * indent, ' ') + "--> " + std::to_string(node->value) + "\n";
    sidewaysFrom(node->leftPtr, depth + 1, indent, out);
}

/// One line per level, values separated by ONE space. Use std::queue<const TreeNode *>.
/// Hint: at the start of every level, q.size() is the number of nodes on that level.
/// Skeleton:  push the root; while the queue is not empty: levelSize = q.size();
///            repeat levelSize times: take the front, pop it, append its value to the line,
///            push its left and right child (when they exist); then append the line and '\n'.
std::string BinaryTree::formatLevelOrder() const
{
    std::string out;
    if (rootPtr == nullptr) return out;

    std::queue<const TreeNode *> nodes;
    nodes.push(rootPtr);

    while (!nodes.empty())
    {
        const std::size_t levelSize = nodes.size();
        std::string line;

        for (std::size_t i = 0; i < levelSize; ++i)
        {
            const TreeNode *node = nodes.front();
            nodes.pop();

            if (i > 0) line += " ";
            line += std::to_string(node->value);

            if (node->leftPtr != nullptr) nodes.push(node->leftPtr);
            if (node->rightPtr != nullptr) nodes.push(node->rightPtr);
        }

        out += line + "\n";
    }

    return out;
}

/// Preorder in ONE line, values separated by ONE space. Use std::stack<const TreeNode *>.
/// Skeleton: the same loop as the level order, with a stack: take the top, pop it, append its
/// value, push the RIGHT child, then push the LEFT child (LIFO: the left one comes out first).
std::string BinaryTree::formatDfs() const
{
    std::string out;
    if (rootPtr == nullptr) return out;

    std::stack<const TreeNode *> nodes;
    nodes.push(rootPtr);

    while (!nodes.empty())
    {
        const TreeNode *node = nodes.top();
        nodes.pop();

        out += std::to_string(node->value) + " ";

        if (node->rightPtr != nullptr) nodes.push(node->rightPtr);
        if (node->leftPtr != nullptr) nodes.push(node->leftPtr);
    }

    // Remove the trailing space
    if (!out.empty()) out.back() = '\n';

    return out;
}
// ===== END PART 1 (do not remove this marker) =====

// ===== BEGIN PART 2 (do not remove this marker) =====
// ============================================================
// PART 2: Binary serialization (write / read, no << and no >>)
// ============================================================

/// Writes ONE position: a 0 byte for a missing child, or a 1 byte + the value (std::int32_t)
/// + the left subtree + the right subtree. Recursive, preorder.
void BinaryTree::writeNode(const TreeNode *node, std::ofstream &out)
{
    const char marker = node == nullptr ? 0 : 1;
    out.write(&marker, sizeof(marker));

    if (node == nullptr) return;

    const std::int32_t value = node->value;
    out.write(reinterpret_cast<const char *>(&value), sizeof(value));
    writeNode(node->leftPtr, out);
    writeNode(node->rightPtr, out);
}

/// Opens the file (std::ios::binary), writes kMagic, the count as std::int32_t, then the body.
/// Throws TreeFileError if the file cannot be opened or if writing fails (flush, then check the stream).
void BinaryTree::save(const std::string &filename) const
{
    std::ofstream out(filename, std::ios::binary);
    if (!out) throw TreeFileError("Failed to open file for writing: " + filename);

    out.write(kMagic, sizeof(kMagic));
    const std::int32_t count = this->count;
    out.write(reinterpret_cast<const char *>(&count), sizeof(count));
    writeNode(rootPtr, out);

    if (!out.flush() || out.fail()) throw TreeFileError("Failed to write to file");
}

/// Reads ONE position into 'slot'. Check the stream after EVERY read. Reject a marker that is
/// neither 0 nor 1 and a body with more nodes than announced. Link the new node into the tree
/// (slot = node) BEFORE reading its children, and set its parentPtr.
void BinaryTree::readNode(std::ifstream &in, TreeNode *parentPtr, TreeNode *&slot,
                          std::int32_t &nodesRead, std::int32_t expectedCount)
{
    char marker = 0;
    in.read(&marker, sizeof(marker));
    if (!in) throw TreeFileError("Failed to read a node marker");

    if (marker == 0)
    {
        slot = nullptr;
        return;
    }
    if (marker != 1) throw TreeFileError("Invalid node marker");
    if (nodesRead >= expectedCount) throw TreeFileError("Tree body contains more nodes than announced");

    std::int32_t value = 0;
    in.read(reinterpret_cast<char *>(&value), sizeof(value));
    if (!in) throw TreeFileError("Failed to read a node value");

    TreeNode *node = new TreeNode(static_cast<int>(value));
    node->parentPtr = parentPtr;
    slot = node;
    ++nodesRead;

    readNode(in, node, node->leftPtr, nodesRead, expectedCount);
    readNode(in, node, node->rightPtr, nodesRead, expectedCount);
}

/// Restoring constructor. Open the file, check the magic and the count, read the body with
/// readNode, check that nodesRead equals the announced count. Any problem: throw TreeFileError.
/// A half-built tree must be destroyed (try / catch (...) { destroy(newRoot); throw; }).
BinaryTree::BinaryTree(const std::string &filename) : rootPtr(nullptr), count(0)
{
    std::ifstream in(filename, std::ios::binary);
    if (!in) throw TreeFileError("Failed to open file for reading: " + filename);

    char magic[4];
    in.read(magic, sizeof(magic));
    if (!in || std::memcmp(magic, kMagic, sizeof(kMagic)) != 0) throw TreeFileError("Invalid file format");

    std::int32_t expectedCount = 0;
    in.read(reinterpret_cast<char *>(&expectedCount), sizeof(expectedCount));
    if (!in || expectedCount < 0) throw TreeFileError("Failed to read node count");

    TreeNode *newRoot = nullptr;
    std::int32_t nodesRead = 0;
    try
    {
        readNode(in, nullptr, newRoot, nodesRead, expectedCount);
        if (nodesRead != expectedCount) throw TreeFileError("Node count mismatch");
    }
    catch (...)
    {
        destroy(newRoot);
        throw;
    }

    rootPtr = newRoot;
    count = nodesRead;
}
// ===== END PART 2 (do not remove this marker) =====