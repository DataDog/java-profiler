---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 14 |
| Allocations | 84 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796642562 59
1796642567 59
1796642572 59
1796642577 59
1796642582 59
1796642587 59
1796642592 59
1796642597 59
1796642602 59
1796642607 59
1796642612 59
1796642617 59
1796642622 59
1796642627 64
1796642632 64
1796642637 64
1796642642 64
1796642647 64
1796642652 64
1796642657 64
```
</details>

---

