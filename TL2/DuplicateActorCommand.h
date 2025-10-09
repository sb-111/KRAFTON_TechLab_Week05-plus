/**
 * DuplicateActorCommand.h
 * Alt+드래그로 액터를 복제하는 커맨드 (Undo 가능)
 */
#pragma once
#include "EditorCommand.h"

class AActor;
class UWorld;

class DuplicateActorCommand : public IEditorCommand
{
public:
    DuplicateActorCommand(UWorld* InWorld, AActor* InSourceActor);
    virtual ~DuplicateActorCommand() = default;

    virtual void Execute() override;
    virtual void Undo() override;
    virtual const char* GetName() const override { return "Duplicate Actor"; }

    // 복제된 액터를 반환 (Execute 후 호출)
    AActor* GetDuplicatedActor() const { return DuplicatedActor; }

private:
    AActor* SourceActor;         // 초기 원본 액터
    AActor* DuplicatedActor;     // 복제된 액터 (월드에 스폰됨)
    AActor* UndoTemplate;        // Undo 시 저장하는 템플릿 (Redo용)

    // Redo를 위해 저장하는 복제된 액터의 최종 Transform
    FVector SavedLocation;
    FQuat SavedRotation;
    FVector SavedScale;
};
