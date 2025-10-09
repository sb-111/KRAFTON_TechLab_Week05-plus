/**
 * EditorCommandHistory.cpp
 * Undo/Redo 기능을 위한 커맨드 히스토리 관리자 구현
 */
#include "pch.h"
#include "EditorCommandHistory.h"

UEditorCommandHistory& UEditorCommandHistory::GetInstance()
{
    static UEditorCommandHistory Instance;
    return Instance;
}

UEditorCommandHistory::~UEditorCommandHistory()
{
    Clear();
}

void UEditorCommandHistory::ExecuteCommand(IEditorCommand* Command)
{
    if (!Command)
    {
        UE_LOG("EditorCommandHistory: Cannot execute null command");
        return;
    }

    // 커맨드 실행
    Command->Execute();

    // Undo 스택에 추가
    UndoStack.push(Command);

    // 새로운 커맨드가 실행되면 Redo 스택 초기화
    while (!RedoStack.empty())
    {
        IEditorCommand* RedoCmd = RedoStack.top();
        RedoStack.pop();
        delete RedoCmd;
    }

    UE_LOG("EditorCommandHistory: Executed command - %s", Command->GetName());
}

void UEditorCommandHistory::Undo()
{
    if (!CanUndo())
    {
        UE_LOG("EditorCommandHistory: Nothing to undo");
        return;
    }

    // Undo 스택에서 커맨드 가져오기
    IEditorCommand* Command = UndoStack.top();
    UndoStack.pop();

    // 실행 취소
    Command->Undo();

    // Redo 스택에 추가
    RedoStack.push(Command);

    UE_LOG("EditorCommandHistory: Undone command - %s", Command->GetName());
}

void UEditorCommandHistory::Redo()
{
    if (!CanRedo())
    {
        UE_LOG("EditorCommandHistory: Nothing to redo");
        return;
    }

    // Redo 스택에서 커맨드 가져오기
    IEditorCommand* Command = RedoStack.top();
    RedoStack.pop();

    // 다시 실행
    Command->Execute();

    // Undo 스택에 추가
    UndoStack.push(Command);

    UE_LOG("EditorCommandHistory: Redone command - %s", Command->GetName());
}

bool UEditorCommandHistory::CanUndo() const
{
    return !UndoStack.empty();
}

bool UEditorCommandHistory::CanRedo() const
{
    return !RedoStack.empty();
}

void UEditorCommandHistory::Clear()
{
    // Undo 스택 정리
    while (!UndoStack.empty())
    {
        IEditorCommand* Command = UndoStack.top();
        UndoStack.pop();
        delete Command;
    }

    // Redo 스택 정리
    while (!RedoStack.empty())
    {
        IEditorCommand* Command = RedoStack.top();
        RedoStack.pop();
        delete Command;
    }

    UE_LOG("EditorCommandHistory: History cleared");
}
