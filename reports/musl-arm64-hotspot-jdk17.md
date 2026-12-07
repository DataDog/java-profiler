---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 06:27:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 8 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 827 |
| Sample Rate | 13.78/sec |
| Health Score | 861% |
| Threads | 10 |
| Allocations | 512 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796642552 64
1796642557 64
1796642562 64
1796642567 64
1796642572 64
1796642577 64
1796642582 64
1796642587 64
1796642592 64
1796642597 64
1796642602 64
1796642607 64
1796642612 64
1796642617 64
1796642622 64
1796642627 64
1796642632 64
1796642637 64
1796642642 64
1796642647 64
```
</details>

---

