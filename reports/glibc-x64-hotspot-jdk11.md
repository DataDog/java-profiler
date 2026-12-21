---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:58:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 167 |
| Sample Rate | 2.78/sec |
| Health Score | 174% |
| Threads | 13 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 75-84 cores)</summary>

```
1797861113 84
1797861118 84
1797861123 84
1797861128 84
1797861133 84
1797861138 84
1797861143 84
1797861148 84
1797861153 84
1797861159 84
1797861164 82
1797861169 82
1797861174 82
1797861179 82
1797861184 82
1797861189 82
1797861194 82
1797861199 84
1797861204 84
1797861209 75
```
</details>

---

