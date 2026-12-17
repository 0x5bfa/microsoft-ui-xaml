# WinUI 再編後の移植監査

旧実装の比較起点は `c5e3d0ce6` です。ファイル比較のスナップショットは `db19e6e53`、修正結果を取り込んだ時点の `infra` は `e66a3d9d4` です。

## 修正を再開するとき

テスト移植を除く修正対象は1,428行です。278行が完了済みで、残り1,150行には一部完了の102行を含みます。件数は旧ファイルの台帳行数です。同じ変更で複数行を閉じられます。

- [機能別の残作業と現行の入口](remaining-work-overview.md)
- [残り1,150行の明細](remaining-work-paths.csv) と [機能別集計](remaining-work-by-feature.csv)
- [種別別・テスト対象外を反映した集計](repair-scope.csv) と [作業単位の修正履歴](repair-work-items.csv)
- [既存証拠による一括判定](existing-evidence-batches.csv) と [テスト専用と判明した旧入力](repair-test-build-scope.csv)
- [旧比較用作業ツリーの未コミット差分](legacy-comparison-worktrees.md)

## 元の監査と証拠

[全件台帳](ledger.csv) は旧ファイル28,770行を保持します。監査時の判定、現行候補、修正根拠を同じ行で確認できます。

[過去の調査報告・比較表](historical-evidence.zip) には、旧配置で作成した `report.md`、`repair-map.md`、`test-migration-progress.md` と補足CSVを保存しました。報告内で参照している実行ログや生成物の元の配置は `artifacts/retirement-audit/db19e6e53/` です。一部のリンクは、元の作業環境でのみ参照できます。

一括判定で直接参照した証拠は、[列挙名の実行比較](runtime-xaml-literal-repair.csv)、[列挙値テーブル](runtime-platform-enum-repair.csv)、[依存関係プロパティの実行ログ](runtime-repair-DebugFinal-verified-probe.txt)、[公開APIのETW発行点](abi-trace-per-file-coverage.csv) です。
