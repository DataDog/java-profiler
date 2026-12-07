---
layout: default
title: glibc-arm64-openj9-jdk11
---

## glibc-arm64-openj9-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:31:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | openj9 |
| Java | jdk11 |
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
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 12 |
| Allocations | 47 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796642747 64
1796642752 64
1796642757 64
1796642762 64
1796642767 64
1796642772 64
1796642777 64
1796642782 64
1796642787 64
1796642792 64
1796642797 64
1796642802 64
1796642807 64
1796642812 64
1796642817 64
1796642822 64
1796642827 64
1796642832 64
1796642837 64
1796642842 64
```
</details>

---

