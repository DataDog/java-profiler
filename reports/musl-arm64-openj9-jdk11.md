---
layout: default
title: musl-arm64-openj9-jdk11
---

## musl-arm64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:27:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | openj9 |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 61 |
| Sample Rate | 1.02/sec |
| Health Score | 64% |
| Threads | 8 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 289 |
| Sample Rate | 4.82/sec |
| Health Score | 301% |
| Threads | 10 |
| Allocations | 131 |

<details>
<summary>CPU Timeline (4 unique values: 33-40 cores)</summary>

```
1796642532 33
1796642537 33
1796642542 33
1796642547 35
1796642552 35
1796642557 35
1796642562 35
1796642567 35
1796642572 35
1796642577 35
1796642582 35
1796642587 40
1796642592 40
1796642597 40
1796642602 36
1796642607 36
1796642612 36
1796642617 36
1796642622 36
1796642627 36
```
</details>

---

