/**
 * EditorCommand.h
 * Command Pattern 구현 - 에디터 작업의 실행 취소(Undo)/다시 실행(Redo)을 위한 인터페이스
 */
#pragma once

class UWorld;

/**
 * IEditorCommand
 * 모든 에디터 커맨드의 기본 인터페이스
 */
class IEditorCommand
{
public:
    virtual ~IEditorCommand() = default;

    /**
     * 커맨드를 실행합니다.
     */
    virtual void Execute() = 0;

    /**
     * 커맨드를 실행 취소합니다.
     */
    virtual void Undo() = 0;

    /**
     * 커맨드의 이름을 반환합니다 (디버깅용).
     */
    virtual const char* GetName() const = 0;

protected:
    UWorld* EditorWorld = nullptr;
};
