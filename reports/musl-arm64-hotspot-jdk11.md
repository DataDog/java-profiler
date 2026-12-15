---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 15:13:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 107 |
| Sample Rate | 1.78/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 40 |
| Sample Rate | 0.67/sec |
| Health Score | 42% |
| Threads | 11 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 44-46 cores)</summary>

```
1797365123 46
1797365128 46
1797365133 46
1797365138 46
1797365143 46
1797365148 46
1797365153 46
1797365158 46
1797365163 46
1797365168 46
1797365173 46
1797365178 46
1797365183 46
1797365188 46
1797365193 46
1797365198 46
1797365203 46
1797365208 44
1797365213 44
1797365218 44
```
</details>

---

