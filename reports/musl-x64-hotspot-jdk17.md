---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 10:41:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 88 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 85-88 cores)</summary>

```
1796917028 85
1796917033 85
1796917038 85
1796917043 85
1796917048 85
1796917053 85
1796917058 85
1796917063 85
1796917068 85
1796917073 85
1796917078 85
1796917083 85
1796917088 85
1796917093 85
1796917098 85
1796917103 85
1796917108 85
1796917113 85
1796917118 86
1796917123 86
```
</details>

---

