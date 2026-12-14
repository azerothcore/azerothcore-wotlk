module github.com/azerothcore/azerothcore-wotlk/e2e

go 1.26.0

require (
	github.com/azerothcore/AzerothGhost v1.0.11-0.20261212235005-1ccd150bfec6
	github.com/go-sql-driver/mysql v1.10.0
)

require filippo.io/edwards25519 v1.2.0 // indirect

// Pinned to azerothcore/AzerothGhost main at 1ccd150 (no tag carries its update-object parser fixes yet)
// (module github.com/azerothcore/AzerothGhost; Go 1.26). Move to the next tag once one is cut.
// Local co-dev: go.work (gitignored). CI: go mod download from this pin.
