---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 23:58:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 10 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 8 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 10-30 cores)</summary>

```
1797569662 10
1797569667 10
1797569672 10
1797569677 10
1797569682 10
1797569687 10
1797569692 30
1797569697 30
1797569702 30
1797569707 30
1797569712 30
1797569717 30
1797569722 30
1797569727 30
1797569732 30
1797569737 30
1797569742 30
1797569747 30
1797569752 30
1797569757 30
```
</details>

---

