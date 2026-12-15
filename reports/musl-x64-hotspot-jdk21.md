---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 14:35:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 47-50 cores)</summary>

```
1797363082 48
1797363087 50
1797363092 50
1797363097 50
1797363102 50
1797363107 50
1797363112 50
1797363117 50
1797363122 50
1797363127 50
1797363132 50
1797363137 50
1797363142 50
1797363147 50
1797363152 50
1797363157 50
1797363162 50
1797363167 50
1797363172 47
1797363177 47
```
</details>

---

