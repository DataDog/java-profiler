---
layout: default
title: glibc-arm64-openj9-jdk25
---

## glibc-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:31:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 14 |
| Allocations | 60 |

<details>
<summary>CPU Timeline (3 unique values: 47-64 cores)</summary>

```
1796642742 64
1796642747 64
1796642752 64
1796642757 64
1796642763 64
1796642768 64
1796642773 64
1796642778 64
1796642783 64
1796642788 64
1796642793 64
1796642798 64
1796642803 64
1796642808 64
1796642813 64
1796642818 64
1796642823 64
1796642828 64
1796642833 64
1796642838 64
```
</details>

---

