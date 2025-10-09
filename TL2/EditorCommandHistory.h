/**
 * EditorCommandHistory.h
 * Undo/Redo 기능을 위한 커맨드 히스토리 관리자
 */
#pragma once
#include <stack>
#include "EditorCommand.h"

class UEditorCommandHistory
{
public:
    static UEditorCommandHistory& GetInstance();

    /**
     * 커맨드를 실행하고 Undo 스택에 추가합니다.
     */
    void ExecuteCommand(IEditorCommand* Command);

    /**
     * 마지막 커맨드를 실행 취소하고 Redo 스택으로 이동합니다.
     */
    void Undo();

    /**
     * 마지막으로 취소한 커맨드를 다시 실행합니다.
     */
    void Redo();

    /**
     * Undo 가능한 커맨드가 있는지 확인합니다.
     */
    bool CanUndo() const;

    /**
     * Redo 가능한 커맨드가 있는지 확인합니다.
     */
    bool CanRedo() const;

    /**
     * 모든 히스토리를 삭제합니다.
     */
    void Clear();

private:
    UEditorCommandHistory() = default;
    ~UEditorCommandHistory();

    std::stack<IEditorCommand*> UndoStack;
    std::stack<IEditorCommand*> RedoStack;

    // 싱글톤 복사 방지
    UEditorCommandHistory(const UEditorCommandHistory&) = delete;
    UEditorCommandHistory& operator=(const UEditorCommandHistory&) = delete;
};
