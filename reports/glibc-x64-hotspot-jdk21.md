---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 07:09:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (3 unique values: 57-66 cores)</summary>

```
1797509162 59
1797509167 59
1797509172 59
1797509177 59
1797509182 59
1797509187 59
1797509192 59
1797509197 59
1797509202 59
1797509207 59
1797509212 59
1797509217 59
1797509222 59
1797509227 59
1797509232 59
1797509237 59
1797509242 57
1797509247 57
1797509252 57
1797509257 57
```
</details>

---

