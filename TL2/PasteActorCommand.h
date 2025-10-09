/**
 * PasteActorCommand.h
 * Ctrl+V로 액터를 붙여넣기하는 커맨드 (Undo 가능)
 */
#pragma once
#include "EditorCommand.h"
#include "UEContainer.h"

class AActor;
class UWorld;

class PasteActorCommand : public IEditorCommand
{
public:
    PasteActorCommand(UWorld* InWorld);
    virtual ~PasteActorCommand() = default;

    virtual void Execute() override;
    virtual void Undo() override;
    virtual const char* GetName() const override { return "Paste Actor"; }

private:
    TArray<AActor*> PastedActors;   // 붙여넣기로 생성된 액터들
    TArray<AActor*> SourceActors;   // 복사 원본 액터들 (Redo용)
    bool bFirstExecution = true;     // 첫 실행 여부 (Redo 구분용)
};
