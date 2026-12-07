---
layout: default
title: musl-arm64-openj9-jdk21
---

## musl-arm64-openj9-jdk21 - ✅ PASS

**Date:** 2026-12-07 06:30:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | openj9 |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 140 |
| Sample Rate | 2.33/sec |
| Health Score | 146% |
| Threads | 12 |
| Allocations | 76 |

<details>
<summary>CPU Timeline (3 unique values: 52-59 cores)</summary>

```
1796642702 59
1796642707 59
1796642712 59
1796642717 59
1796642722 54
1796642727 54
1796642732 54
1796642737 54
1796642742 59
1796642747 59
1796642752 59
1796642757 59
1796642762 59
1796642767 59
1796642772 59
1796642777 59
1796642782 52
1796642787 52
1796642792 52
1796642797 52
```
</details>

---

