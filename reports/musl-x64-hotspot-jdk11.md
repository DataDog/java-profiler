---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 20:14:10 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 10 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (2 unique values: 82-83 cores)</summary>

```
1797469748 82
1797469753 83
1797469758 83
1797469763 83
1797469768 83
1797469773 83
1797469779 83
1797469784 83
1797469789 83
1797469794 83
1797469799 83
1797469804 83
1797469809 83
1797469814 83
1797469819 83
1797469824 83
1797469829 83
1797469834 83
1797469839 83
1797469844 83
```
</details>

---

