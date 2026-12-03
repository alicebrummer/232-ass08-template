#ifndef UNITY_H
#define UNITY_H
#include "unity.h"
#endif

#include "code.hpp"
#include <cstdio>
#include <fstream>
#include <cstring>
#include <string>

// The sample tree used in many tests:  10 (left 5 (left 3, right 7), right 20)
// Build it with setRoot / addLeft / addRight.
// Temporary files: choose a file name, and remove it at the end with std::remove(name).

// ============================================================
// PART 1 Tests: text views
// ============================================================

/// Create an EMPTY BinaryTree.
/// Verify that formatSideways(), formatLevelOrder() and formatDfs() all return "".
void test_format_empty_tree_is_empty_string(void)
{
    BinaryTree tree;

    TEST_ASSERT_EQUAL_STRING("", tree.formatSideways().c_str());
    TEST_ASSERT_EQUAL_STRING("", tree.formatLevelOrder().c_str());
    TEST_ASSERT_EQUAL_STRING("", tree.formatDfs().c_str());
}

/// A tree with ONLY the root 42.
/// Verify formatSideways() returns "--> 42\n".
void test_format_sideways_single_node(void)
{
    BinaryTree tree;
    tree.setRoot(42);

    TEST_ASSERT_EQUAL_STRING("--> 42\n", tree.formatSideways().c_str());
}

/// Build the sample tree.
/// Verify formatLevelOrder() returns "10\n5 20\n3 7\n".
void test_format_level_order_levels(void)
{
    BinaryTree tree;
    tree.setRoot(10);

    TreeNode *root = const_cast<TreeNode *>(tree.getRoot());
    tree.addLeft(root, 5);
    tree.addRight(root, 20);

    TreeNode *left = const_cast<TreeNode *>(root->getLeft());
    tree.addLeft(left, 3);
    tree.addRight(left, 7);

    TEST_ASSERT_EQUAL_STRING("10\n5 20\n3 7\n", tree.formatLevelOrder().c_str());
}

/// Build the sample tree.
/// Verify formatDfs() returns "10 5 3 7 20\n".
void test_format_dfs_preorder(void)
{
    BinaryTree tree;
    tree.setRoot(10);

    TreeNode *root = const_cast<TreeNode *>(tree.getRoot());
    tree.addLeft(root, 5);
    tree.addRight(root, 20);

    TreeNode *left = const_cast<TreeNode *>(root->getLeft());
    tree.addLeft(left, 3);
    tree.addRight(left, 7);

    TEST_ASSERT_EQUAL_STRING("10 5 3 7 20\n", tree.formatDfs().c_str());
}
// ============================================================
// PART 2 Tests: binary files
// ============================================================

/// Build the sample tree. save() it to a file, then restore it with BinaryTree loaded(filename).
/// Verify loaded.size() is 5 and loaded.preorder() and loaded.inorder() equal those of the original.
/// Remove the file at the end.
void test_save_and_load_roundtrip(void)
{
    BinaryTree tree;
    tree.setRoot(10);

    TreeNode *root = const_cast<TreeNode *>(tree.getRoot());
    tree.addLeft(root, 5);
    tree.addRight(root, 20);

    TreeNode *left = const_cast<TreeNode *>(root->getLeft());
    tree.addLeft(left, 3);
    tree.addRight(left, 7);

    const std::string filename = "test_tree.bin";
    tree.save(filename);

    BinaryTree loaded(filename);

    TEST_ASSERT_EQUAL_INT(5, loaded.size());
    TEST_ASSERT_TRUE(loaded.preorder() == tree.preorder());
    TEST_ASSERT_TRUE(loaded.inorder() == tree.inorder());

    std::remove(filename.c_str());
}
/// Save an EMPTY tree and load it back.
/// Verify the loaded tree is empty() and its size() is 0. Remove the file.
void test_save_and_load_empty_tree(void)
{
    BinaryTree tree;
    const std::string filename = "empty_tree_test.bin";
    tree.save(filename);

    bool loadedEmpty = false;
    std::size_t loadedSize = 1;
    {
        BinaryTree loaded(filename);
        loadedEmpty = loaded.empty();
        loadedSize = loaded.size();
    }

    std::remove(filename.c_str());
    TEST_ASSERT_TRUE(loadedEmpty);
    TEST_ASSERT_TRUE(loadedSize == 0);
}

/// Try to construct a BinaryTree from a file that does not exist.
/// Verify that TreeFileError is thrown (use try / catch and a bool flag).
void test_load_missing_file_throws(void)
{
    bool thrown = false;
    try
    {
        BinaryTree tree("non_existent_file.bin");
    }
    catch (const TreeFileError &)
    {
        thrown = true;
    }
    TEST_ASSERT_TRUE(thrown);
}

/// Create a file with std::ofstream (binary) that holds the 4 bytes "XXXX", then a std::int32_t 0
/// and a 0 byte (use write(), not <<). Try to construct a BinaryTree from it.
/// Verify that TreeFileError is thrown. Remove the file.
void test_load_wrong_magic_throws(void)
{
    const std::string filename = "wrong_magic_test.bin";
    {
        std::ofstream out(filename, std::ios::binary);
        out.write("XXXX", 4);
        std::int32_t count = 0;
        out.write(reinterpret_cast<const char *>(&count), sizeof(count));
        char marker = 0;
        out.write(&marker, sizeof(marker));
    }
    bool thrown = false;
    try
    {
        BinaryTree tree(filename);
    }
    catch (const TreeFileError &)
    {
        thrown = true;
    }
    std::remove(filename.c_str());
    TEST_ASSERT_TRUE(thrown);
}
