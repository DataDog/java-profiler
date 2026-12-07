---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:32:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 555 |
| Sample Rate | 9.25/sec |
| Health Score | 578% |
| Threads | 9 |
| Allocations | 386 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 754 |
| Sample Rate | 12.57/sec |
| Health Score | 786% |
| Threads | 9 |
| Allocations | 541 |

<details>
<summary>CPU Timeline (3 unique values: 31-57 cores)</summary>

```
1796642751 49
1796642756 49
1796642761 49
1796642766 49
1796642771 49
1796642776 49
1796642781 49
1796642786 49
1796642791 49
1796642796 57
1796642801 57
1796642806 57
1796642811 57
1796642816 57
1796642821 57
1796642826 57
1796642831 57
1796642836 57
1796642841 57
1796642846 57
```
</details>

---

