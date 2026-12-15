---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 14:35:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 28-46 cores)</summary>

```
1797363128 28
1797363133 28
1797363138 28
1797363143 28
1797363148 28
1797363153 28
1797363158 28
1797363163 28
1797363168 28
1797363173 28
1797363178 28
1797363183 28
1797363189 28
1797363194 46
1797363199 46
1797363204 46
1797363209 46
1797363214 46
1797363219 46
1797363224 46
```
</details>

---

