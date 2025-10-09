/**
 * PasteActorCommand.cpp
 * Ctrl+V로 액터를 붙여넣기하는 커맨드 구현
 */
#include "pch.h"
#include "PasteActorCommand.h"
#include "EditorClipboard.h"
#include "Actor.h"
#include "SelectionManager.h"
#include "GizmoActor.h"
#include "UI/UIManager.h"

PasteActorCommand::PasteActorCommand(UWorld* InWorld)
{
    EditorWorld = InWorld;
}

void PasteActorCommand::Execute()
{
    if (!EditorWorld)
    {
        UE_LOG("PasteActorCommand: EditorWorld is null");
        return;
    }

    // 첫 실행: 클립보드에서 원본 액터 저장
    if (bFirstExecution)
    {
        UEditorClipboard& Clipboard = UEditorClipboard::GetInstance();

        if (!Clipboard.HasCopiedActors())
        {
            UE_LOG("PasteActorCommand: Nothing to paste");
            return;
        }

        // 클립보드의 원본 액터 저장 (Redo용)
        const TArray<AActor*>& CopiedActors = Clipboard.GetCopiedActors();
        for (AActor* Actor : CopiedActors)
        {
            if (Actor)
            {
                SourceActors.push_back(Actor);
            }
        }

        bFirstExecution = false;
    }

    // 저장된 원본 액터로부터 복제
    for (AActor* SourceActor : SourceActors)
    {
        if (!SourceActor)
        {
            UE_LOG("PasteActorCommand: Source actor is null (may have been deleted)");
            continue;
        }

        // 액터 복제
        AActor* DuplicatedActor = Cast<AActor>(SourceActor->Duplicate());
        if (!DuplicatedActor)
        {
            UE_LOG("PasteActorCommand: Failed to duplicate actor");
            continue;
        }

        // 위치는 원본과 동일하게 설정
        DuplicatedActor->SetActorLocation(SourceActor->GetActorLocation());

        // 월드에 스폰
        EditorWorld->SpawnActor(DuplicatedActor);
        PastedActors.push_back(DuplicatedActor);
    }

    if (PastedActors.empty())
    {
        UE_LOG("PasteActorCommand: No actors pasted");
        return;
    }

    // 붙여넣은 액터들을 선택
    USelectionManager::GetInstance().ClearSelection();
    for (AActor* Actor : PastedActors)
    {
        USelectionManager::GetInstance().SelectActor(Actor);
    }

    // 첫 번째 액터를 Gizmo 타겟으로 설정
    AGizmoActor* GizmoActor = EditorWorld->GetGizmoActor();
    if (GizmoActor && !PastedActors.empty())
    {
        GizmoActor->SetTargetActor(PastedActors[0]);
        GizmoActor->SetActorLocation(PastedActors[0]->GetActorLocation());
    }

    // UI 업데이트
    UUIManager::GetInstance().SetPickedActor(PastedActors[0]);

    UE_LOG("PasteActorCommand: Pasted %d actor(s)", PastedActors.size());
}

void PasteActorCommand::Undo()
{
    if (!EditorWorld)
    {
        UE_LOG("PasteActorCommand: EditorWorld is null");
        return;
    }

    // 생성된 액터들을 월드에서 삭제
    for (AActor* Actor : PastedActors)
    {
        if (Actor)
        {
            EditorWorld->DestroyActor(Actor);
        }
    }

    UE_LOG("PasteActorCommand: Undone - Deleted %d actor(s)", PastedActors.size());

    // PastedActors 비우기 (Redo 시 다시 채워짐)
    PastedActors.clear();

    // 선택 해제
    USelectionManager::GetInstance().ClearSelection();

    // Gizmo 타겟 해제
    AGizmoActor* GizmoActor = EditorWorld->GetGizmoActor();
    if (GizmoActor)
    {
        GizmoActor->SetTargetActor(nullptr);
    }

    // UI 업데이트
    UUIManager::GetInstance().SetPickedActor(nullptr);
}
